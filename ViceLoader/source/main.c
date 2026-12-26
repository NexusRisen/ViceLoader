/*
 * Vice Loader — PS5 payload loader for Vice Custom Mod (GTA VI).
 *
 * Targets PS5 firmware up to 14.42 (via updated ps5-payload-sdk + ps5debug-NG v1.3.4+ on
 * 127.0.0.1:744) with dynamic eboot.bin base detection, multi-region/version profile matching,
 * runtime GameOffsets injection, and pre-hook safety validation.
 *
 * Hooks installed into the running GTA VI process (all addresses resolved from the matched
 * GameOffsets profile):
 *   - game fn-ptr slot (game_base + pad_callback_slot_rva) -> menu pad_hook
 *   - game fn-ptr slot (onacquire_slot)                    -> menu acq_hook
 *   - `call native_lock` inside nat_PLAYER_PED_ID          -> trampoline -> script_hook
 */
#include <ps5/kernel.h>

#include <elf.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/user.h>
#include <netinet/in.h>
#include <unistd.h>

typedef struct notify_request {
	char useless1[45];
	char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

#include "game_offsets.h"
#include "menu_syms.h" /* MENU_SYM_* offsets of the embedded ViceMenu.elf */
#include "region_profiles.h"
#include "visual_sites.h"

#define LOG_PATH "/data/vice_loader.log"

/* ps5debug-NG wire protocol (supports PS5 FW up to 14.42 in v1.3.4+) */
#define PS5DEBUG_PORT 744
#define PACKET_MAGIC 0xFFAABBCCu
#define CMD_PROC_LIST 0xBDAA0001u
#define CMD_PROC_READ 0xBDAA0002u
#define CMD_PROC_WRITE 0xBDAA0003u
#define CMD_PROC_MAPS 0xBDAA0004u
#define CMD_PROC_PROTECT 0xBDAA0008u
#define CMD_PROC_ALLOC 0xBDAA000Bu
#define CMD_PROC_ALLOC_HINTED 0xBDAA000Eu
#define CMD_SUCCESS 0x80000000u

struct cmd_packet {
	uint32_t magic;
	uint32_t cmd;
	uint32_t datalen;
} __attribute__((packed));

struct proc_list_entry {
	char name[32];
	int32_t pid;
} __attribute__((packed));

struct cmd_proc_rw_packet {
	uint32_t pid;
	uint64_t address;
	uint32_t length;
} __attribute__((packed));

struct cmd_proc_maps_packet {
	uint32_t pid;
} __attribute__((packed));

struct proc_vm_map_entry {
	char name[32];
	uint64_t start;
	uint64_t end;
	uint64_t offset;
	uint16_t prot;
} __attribute__((packed));

struct cmd_proc_protect_packet {
	uint32_t pid;
	uint64_t address;
	uint32_t length;
	uint32_t prot;
} __attribute__((packed));

struct cmd_proc_alloc_packet {
	uint32_t pid;
	uint32_t length;
} __attribute__((packed));

struct cmd_proc_alloc_hinted_packet {
	uint32_t pid;
	uint64_t hint;
	uint32_t length;
} __attribute__((packed));

/* Default eboot base when CMD_PROC_MAPS cannot identify a custom mapping */
#define DEFAULT_GAME_IMAGE_BASE 0x400000ul

/* Control page: the menu finds everything it needs here (see ViceMenu/src/types.h ControlBlock). */
#define CTRL_ADDR 0x9200000000ul
#define CTRL_PAGE_SIZE 0x4000
#define CTRL_MAGIC 0x324c4e454d534242ul /* "BBSMENL2" (kept compatible with menu checks) */
#define EXT_SIZE 0x10000

extern const uint8_t menu_elf_start[];
extern const uint8_t menu_elf_end[];

static int PID = -1;
static int g_sock = -1;

static void LOG(const char *msg)
{
	FILE *f = fopen(LOG_PATH, "a");
	if (!f) return;
	fputs(msg, f);
	fputc('\n', f);
	fclose(f);
}

static void notify(const char *fmt, ...)
{
	notify_request_t req;
	memset(&req, 0, sizeof(req));
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(req.message, sizeof(req.message), fmt, ap);
	va_end(ap);
	sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

static int connect_ps5debug(int timeout_sec)
{
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return -1;
	if (timeout_sec > 0) {
		struct timeval tv = {.tv_sec = timeout_sec, .tv_usec = 0};
		setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
		setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
	}
	struct sockaddr_in sa = {0};
	sa.sin_family = AF_INET;
	sa.sin_port = htons(PS5DEBUG_PORT);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
		close(s);
		return -1;
	}
	return s;
}

static bool send_all(const void *buf, int len)
{
	const uint8_t *p = buf;
	while (len) {
		int n = (int)write(g_sock, p, len);
		if (n <= 0) return false;
		len -= n;
		p += n;
	}
	return true;
}

static bool recv_all(void *buf, int len)
{
	uint8_t *p = buf;
	while (len) {
		int n = (int)read(g_sock, p, len);
		if (n <= 0) return false;
		len -= n;
		p += n;
	}
	return true;
}

static bool send_cmd(uint32_t cmd, const void *body, uint32_t len)
{
	struct cmd_packet hdr = {PACKET_MAGIC, cmd, len};
	return send_all(&hdr, sizeof(hdr)) && send_all(body, len);
}

static bool recv_status_ok(void)
{
	uint32_t status = 0;
	return recv_all(&status, sizeof(status)) && status == CMD_SUCCESS;
}

static int dbg_status(void)
{
	return recv_status_ok() ? 0 : -1;
}

static bool dbg_read(int pid, uint64_t addr, void *buf, int len)
{
	struct cmd_proc_rw_packet rp = {pid, addr, len};
	if (!send_cmd(CMD_PROC_READ, &rp, sizeof(rp))) return false;
	if (!recv_status_ok()) return false;
	return recv_all(buf, len);
}

static bool dbg_write(int pid, uint64_t addr, const void *buf, int len)
{
	struct cmd_proc_rw_packet wp = {pid, addr, len};
	if (!send_cmd(CMD_PROC_WRITE, &wp, sizeof(wp))) return false;
	if (!recv_status_ok()) return false;
	if (!send_all(buf, len)) return false;
	return dbg_status() == 0;
}

static bool dbg_protect(int pid, uint64_t addr, uint32_t len)
{
	struct cmd_proc_protect_packet pp = {pid, addr, len, 7 /* rwx */};
	if (!send_cmd(CMD_PROC_PROTECT, &pp, sizeof(pp))) return false;
	uint32_t status = 0;
	if (!recv_all(&status, sizeof(status))) return false;
	return status == CMD_SUCCESS;
}

static uint64_t dbg_alloc(int pid, uint32_t len)
{
	struct cmd_proc_alloc_packet ap = {pid, len};
	uint64_t addr = 0;
	if (!send_cmd(CMD_PROC_ALLOC, &ap, sizeof(ap))) return 0;
	if (!recv_status_ok()) return 0;
	if (!recv_all(&addr, sizeof(addr))) return 0;
	return addr;
}

static uint64_t dbg_alloc_hinted(int pid, uint64_t hint, uint32_t len)
{
	struct cmd_proc_alloc_hinted_packet ap = {pid, hint, len};
	uint64_t addr = 0;
	if (!send_cmd(CMD_PROC_ALLOC_HINTED, &ap, sizeof(ap))) return 0;
	bool ok = recv_status_ok();
	recv_all(&addr, sizeof(addr));
	return ok ? addr : 0;
}

static uint64_t rd64(uint64_t addr)
{
	uint64_t v = 0;
	dbg_read(PID, addr, &v, sizeof(v));
	return v;
}

/* Query ps5debug-NG CMD_PROC_MAPS on a dedicated short-lived socket (2s timeout) so it can never
 * hang or desynchronize the main ps5debug command socket if a build responds differently. */
static bool detect_eboot_mapping(uint64_t *out_base, uint64_t *out_text_end)
{
	int saved_sock = g_sock;
	int msock = connect_ps5debug(2);
	if (msock < 0) return false;
	g_sock = msock;

	bool ok = false;
	uint64_t base = 0;
	uint64_t text_end = 0;

	struct cmd_proc_maps_packet mp = {(uint32_t)PID};
	if (send_cmd(CMD_PROC_MAPS, &mp, sizeof(mp)) && recv_status_ok()) {
		uint32_t count = 0;
		if (recv_all(&count, sizeof(count)) && count > 0 && count <= 65536) {
			for (uint32_t i = 0; i < count; ++i) {
				struct proc_vm_map_entry e;
				if (!recv_all(&e, sizeof(e))) break;
				e.name[sizeof(e.name) - 1] = '\0';
				if (base == 0 &&
				    (!strcmp(e.name, "executable") || strstr(e.name, "eboot.bin") ||
				     (e.start == DEFAULT_GAME_IMAGE_BASE && (e.prot & 4)))) {
					if (e.prot & 4) { /* PROT_EXEC */
						base = e.start;
						text_end = e.end;
					}
				}
			}
		}
	}

	close(msock);
	g_sock = saved_sock;
	if (!base) return false;
	*out_base = base;
	*out_text_end = text_end;
	ok = true;
	return ok;
}

/* Check whether the instruction stream at `player_ped_id` contains `call native_lock` (0xE8 rel32). */
static int find_ppid_call_site(uint64_t player_ped_id, uint64_t native_lock)
{
	uint8_t code[0x40];
	memset(code, 0, sizeof(code));
	if (!dbg_read(PID, player_ped_id, code, sizeof(code))) return -1;
	for (int i = 0; i <= 0x3a; ++i) {
		if (code[i] == 0xe8) {
			int32_t rel = 0;
			memcpy(&rel, code + i + 1, sizeof(rel));
			if ((int64_t)player_ped_id + i + 5 + rel == (int64_t)native_lock) return i;
		}
	}
	return -1;
}

/* Check whether `tramp` is reachable via a signed 32-bit relative displacement from both
 * `call_site + 5` and `native_lock`. */
static bool rel32_reachable(uint64_t from, uint64_t to)
{
	int64_t diff = (int64_t)(to - from);
	return diff >= -0x7fffffffll && diff <= 0x7fffffffll;
}

/* Allocate a 16 KiB trampoline page within rel32 reach of both the hook site and native_lock. */
static uint64_t alloc_trampoline_near(uint64_t hook_site, uint64_t native_lock)
{
	uint64_t tramp = dbg_alloc(PID, 0x4000);
	if (tramp && rel32_reachable(hook_site + 5, tramp) && rel32_reachable(tramp + 13, native_lock)) return tramp;

	/* On FW 14.xx, unhinted allocations may land above 0x7f000000; try hinted pages within rel32 reach. */
	static const uint64_t hints[] = {
	    0x10000000ul, 0x20000000ul, 0x30000000ul, 0x40000000ul,
	    0x50000000ul, 0x60000000ul, 0x70000000ul, 0x78000000ul,
	};
	for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); ++i) {
		uint64_t cand = dbg_alloc_hinted(PID, hints[i], 0x4000);
		if (cand && rel32_reachable(hook_site + 5, cand) && rel32_reachable(cand + 13, native_lock)) return cand;
	}
	return 0;
}

/* Match the live eboot.bin against registered region/version profiles without relying on Title ID. */
static bool match_region_profile(uint64_t eboot_base, GameOffsets *out_offs, int *out_ppid_site)
{
	char msg[0x120];
	for (size_t i = 0; i < REGION_PROFILE_COUNT; ++i) {
		GameOffsets cand = kRegionProfiles[i].offsets;
		game_offsets_rebase(&cand, eboot_base);

		uint64_t acq_val = rd64(cand.onacquire_slot);
		int ppid_site = find_ppid_call_site(cand.nat_PLAYER_PED_ID, cand.native_lock);

		snprintf(msg, sizeof(msg), "probe profile [%s]: acq=0x%lx (exp 0x%lx) ppid_site=%d",
		         kRegionProfiles[i].id, acq_val, cand.onacquire_orig, ppid_site);
		LOG(msg);

		if (acq_val == cand.onacquire_orig && ppid_site >= 0) {
			*out_offs = cand;
			*out_ppid_site = ppid_site;
			snprintf(msg, sizeof(msg), "matched profile: %s (%s)", kRegionProfiles[i].id,
			         kRegionProfiles[i].description);
			LOG(msg);
			return true;
		}
	}
	return false;
}

/* Pick the HUD/UI object the menu draws through using the matched profile's hud_list. */
static uint64_t find_hud(uint64_t hud_list_addr)
{
	uint64_t list = rd64(hud_list_addr);
	if (!list) return 0;
	uint32_t count = 0;
	dbg_read(PID, list + 0x1c, &count, sizeof(count));
	uint64_t entries = rd64(list + 0x20);
	if (!count) return 0;

	uint32_t best = 0;
	uint64_t hud = 0;
	for (uint64_t i = 0; i < count && i < 64; ++i, entries += 8) {
		uint64_t obj = rd64(rd64(entries) + 0x1348);
		if (!obj) continue;
		uint64_t desc = rd64(obj + 0xc0);
		if (!desc) continue;
		uint64_t info = rd64(desc + 0x48);
		if (!info) continue;
		char name[0x80];
		memset(name, 0, sizeof(name));
		dbg_read(PID, rd64(info + 0x68), name, sizeof(name));
		name[sizeof(name) - 1] = 0;
		if (!strstr(name, ",824569,")) continue;

		uint32_t score = 0;
		uint64_t p = rd64(rd64(desc + 0x58) + 0xd8);
		if (p && (p = rd64(p)) != 0) score = (uint32_t)rd64(p + 0xe0);
		if (score >= best) {
			best = score;
			hud = obj;
		}
	}
	return best >= 10 ? hud : 0;
}

/* Query ps5debug-NG CMD_PROC_LIST on a dedicated socket (immune to sysctl sandboxing / kinfo_proc changes on FW 14.42). */
static int find_eboot_pid_ps5debug(void)
{
	int saved_sock = g_sock;
	int lsock = connect_ps5debug(2);
	if (lsock < 0) return -1;
	g_sock = lsock;

	int pid = -1;
	struct cmd_packet hdr = {PACKET_MAGIC, CMD_PROC_LIST, 0};
	if (send_all(&hdr, sizeof(hdr)) && recv_status_ok()) {
		uint32_t count = 0;
		if (recv_all(&count, sizeof(count)) && count > 0 && count <= 4096) {
			for (uint32_t i = 0; i < count; ++i) {
				struct proc_list_entry e;
				if (!recv_all(&e, sizeof(e))) break;
				e.name[sizeof(e.name) - 1] = '\0';
				if (!strcmp(e.name, "eboot.bin") || strstr(e.name, "eboot.bin")) pid = e.pid;
			}
		}
	}

	close(lsock);
	g_sock = saved_sock;
	return pid;
}

static int find_eboot_pid(void)
{
	int pid = find_eboot_pid_ps5debug();
	if (pid >= 0) return pid;

	int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
	size_t len = 0;
	if (sysctl(mib, 4, NULL, &len, NULL, 0) != 0 || len == 0) return -1;
	len += len >> 2;
	uint8_t *buf = malloc(len);
	if (!buf || sysctl(mib, 4, buf, &len, NULL, 0) != 0 || len < sizeof(struct kinfo_proc)) {
		free(buf);
		return -1;
	}
	for (size_t off = 0;;) {
		struct kinfo_proc *kp = (struct kinfo_proc *)(buf + off);
		int size = kp->ki_structsize;
		if (size < (int)sizeof(struct kinfo_proc)) break;
		if (!strcmp(kp->ki_comm, "eboot.bin")) pid = kp->ki_pid;
		off += size;
		if (off + sizeof(struct kinfo_proc) > len) break;
	}
	free(buf);
	return pid;
}

static intptr_t resolve(const char *nid)
{
	intptr_t addr = kernel_dynlib_resolve(PID, 1, nid);        /* libkernel */
	if (!addr) addr = kernel_dynlib_resolve(PID, 0x2001, nid); /* libkernel_sys */
	return addr;
}

/* What the 0x220-byte control block written to CTRL_ADDR holds (see ViceMenu/src/types.h ControlBlock). */
struct control_init {
	uint64_t magic;        /* +0x00 "BBSMENL2" */
	uint32_t stop;         /* +0x08 */
	uint32_t loaded;       /* +0x0c */
	uint64_t game_base;    /* +0x10 */
	uint64_t usleep;       /* +0x18 sceKernelUsleep */
	uint64_t image;        /* +0x20 menu image in the game */
	uint64_t image_size;   /* +0x28 */
	uint64_t orig_pad_cb;  /* +0x30 old [game_base + pad_callback_slot_rva] */
	uint64_t orig_acquire; /* +0x38 onacquire_orig */
	uint8_t pad40[0xc0];   /* +0x40 probe area, used by the menu at run time */
	uint64_t hud;          /* +0x100 find_hud() */
	uint32_t pad_status;   /* +0x108 written by the menu at run time */
	uint32_t visual_magic; /* +0x10c LEONIDA_VISUAL_MAGIC once the visual_sites pages are writable */
	uint8_t pad110[0x110];
};
_Static_assert(sizeof(struct control_init) == 0x220, "control block");

static void put64(uint64_t addr, uint64_t v)
{
	dbg_write(PID, addr, &v, sizeof(v));
}

int main(void)
{
	char msg[0x120];
	LOG("=== Vice Loader (Vice Custom Mod) starting ===");

	g_sock = connect_ps5debug(5);
	if (g_sock < 0) {
		LOG("ps5debug-NG not reachable on 127.0.0.1:744 - load ps5debug-NG first");
		notify("Vice Loader: Load ps5debug-NG first (port 744)");
		return 2;
	}

	PID = find_eboot_pid();
	if (PID < 0) {
		LOG("game not running (eboot.bin not found via ps5debug-NG or sysctl)");
		notify("Vice Loader: GTA VI is not running\nStart GTA VI Story Mode first");
		return 1;
	}
	snprintf(msg, sizeof(msg), "pid %d, ps5debug-NG ok", PID);
	LOG(msg);

	if (rd64(CTRL_ADDR) == CTRL_MAGIC) {
		LOG("Vice Custom Mod already loaded - restart the game before reloading");
		notify("Vice Loader: Already loaded (L3 + Square)");
		return 0;
	}

	/* Detect actual eboot.bin base address via CMD_PROC_MAPS (falls back to 0x400000). */
	uint64_t eboot_base = DEFAULT_GAME_IMAGE_BASE;
	uint64_t eboot_text_end = 0;
	if (detect_eboot_mapping(&eboot_base, &eboot_text_end)) {
		snprintf(msg, sizeof(msg), "eboot.bin mapped at 0x%lx (text end 0x%lx)", eboot_base, eboot_text_end);
	} else {
		snprintf(msg, sizeof(msg), "CMD_PROC_MAPS fallback: assuming eboot base 0x%lx", eboot_base);
	}
	LOG(msg);

	/* Match a verified region/version profile BEFORE touching any game memory. */
	GameOffsets offs;
	int ppid_site = -1;
	if (!match_region_profile(eboot_base, &offs, &ppid_site)) {
		GameOffsets def_offs = kRegionProfiles[0].offsets;
		game_offsets_rebase(&def_offs, eboot_base);
		uint64_t got_acq = rd64(def_offs.onacquire_slot);
		LOG("ERROR: unsupported GTA VI region or patch version - aborting safely (no hooks written)");
		LOG("Hint: generate a profile for this region/version with tools/gen_region_profile.py");
		notify("Vice Loader: Unsupported region/patch!\nbase=0x%lx acq=0x%lx", eboot_base, got_acq);
		return 6;
	}

	intptr_t fn_usleep = resolve("1jfXLRVzisc");       /* sceKernelUsleep */
	intptr_t fn_gettimeofday = resolve("ejekcaNQNq0"); /* sceKernelGettimeofday */
	intptr_t fn_utc_to_local = resolve("-o5uEDpN+oY"); /* sceKernelConvertUtcToLocaltime */
	if (!fn_usleep || !fn_gettimeofday || !fn_utc_to_local) {
		snprintf(msg, sizeof(msg), "ERROR: kernel_dynlib_resolve failed (usleep=%lx gtod=%lx utc=%lx) - check ps5-payload-sdk FW 14.42 support",
		         (unsigned long)fn_usleep, (unsigned long)fn_gettimeofday, (unsigned long)fn_utc_to_local);
		LOG(msg);
		notify("Vice Loader: SDK resolve failed on this FW");
		return 7;
	}

	/* Image size = highest PT_LOAD end, rounded up to 16 KiB. */
	const Elf64_Ehdr *eh = (const Elf64_Ehdr *)menu_elf_start;
	const Elf64_Phdr *ph = (const Elf64_Phdr *)(menu_elf_start + eh->e_phoff);
	uint64_t end = 0;
	for (uint64_t i = 0; i < eh->e_phnum; ++i)
		if (ph[i].p_type == PT_LOAD && ph[i].p_vaddr + ph[i].p_memsz > end) end = ph[i].p_vaddr + ph[i].p_memsz;
	uint32_t image_size = ((uint32_t)end + 0x3fff) & ~0x3fffu;

	uint64_t image = dbg_alloc(PID, image_size);
	uint64_t tramp = alloc_trampoline_near(offs.nat_PLAYER_PED_ID + (uint64_t)ppid_site, offs.native_lock);
	uint64_t ext = dbg_alloc(PID, EXT_SIZE);
	uint64_t ctrl = dbg_alloc_hinted(PID, CTRL_ADDR, CTRL_PAGE_SIZE);

	snprintf(msg, sizeof(msg), "IMAGE 0x%lx T 0x%lx ext 0x%lx ctrl 0x%lx", image, tramp, ext, ctrl);
	LOG(msg);
	if (!image || !ext) {
		LOG("alloc failed");
		notify("Vice Loader: Memory alloc failed");
		return 3;
	}
	if (ctrl != CTRL_ADDR) {
		LOG("control page did not land at 0x9200000000 - cannot continue");
		notify("Vice Loader: Control page alloc failed");
		return 4;
	}
	if (!tramp) {
		LOG("trampoline allocation within rel32 reach failed");
		notify("Vice Loader: Trampoline alloc failed");
		return 5;
	}
	(void)dbg_protect(PID, image, image_size);
	(void)dbg_protect(PID, tramp, 0x4000);

	/* Unlock the eboot text pages holding the profile's post-effect toggle sites. */
	uint32_t visual_pages = 0, visual_failed = 0;
	for (uint32_t i = 0; i < VISUAL_SITE_COUNT; ++i) {
		if (!offs.visual_offsets[i]) continue;
		uint64_t page = (offs.game_base + offs.visual_offsets[i]) & ~(uint64_t)(VISUAL_PAGE_SIZE - 1);
		bool seen = false;
		for (uint32_t j = 0; j < i && !seen; ++j)
			seen = offs.visual_offsets[j] &&
			       ((offs.game_base + offs.visual_offsets[j]) & ~(uint64_t)(VISUAL_PAGE_SIZE - 1)) == page;
		if (seen) continue;
		++visual_pages;
		if (!dbg_protect(PID, page, VISUAL_PAGE_SIZE)) ++visual_failed;
	}
	if (visual_pages && !visual_failed) LOG("visual pages unlocked");

	/* Build the image locally: copy PT_LOAD file contents, apply R_X86_64_RELATIVE relocations. */
	uint8_t *local = calloc(1, image_size);
	for (uint64_t i = 0; i < eh->e_phnum; ++i)
		if (ph[i].p_type == PT_LOAD) memcpy(local + ph[i].p_vaddr, menu_elf_start + ph[i].p_offset, ph[i].p_filesz);
	const Elf64_Shdr *sh = (const Elf64_Shdr *)(menu_elf_start + eh->e_shoff);
	for (uint64_t i = 0; i < eh->e_shnum; ++i) {
		if (sh[i].sh_type != SHT_RELA) continue;
		for (uint64_t off = sh[i].sh_offset; off < sh[i].sh_offset + sh[i].sh_size; off += sizeof(Elf64_Rela)) {
			const Elf64_Rela *r = (const Elf64_Rela *)(menu_elf_start + off);
			if (ELF64_R_TYPE(r->r_info) == R_X86_64_RELATIVE) *(uint64_t *)(local + r->r_offset) = image + r->r_addend;
		}
	}
	dbg_write(PID, image, local, image_size);
	free(local);

	put64(CTRL_ADDR + 0x800, ext);

	uint64_t hud = find_hud(offs.hud_list);
	snprintf(msg, sizeof(msg), "hud 0x%lx", hud);
	LOG(msg);

	uint64_t pad_slot = offs.game_base + offs.pad_callback_slot_rva;
	struct control_init cb;
	memset(&cb, 0, sizeof(cb));
	cb.magic = CTRL_MAGIC;
	cb.game_base = offs.game_base;
	cb.usleep = fn_usleep;
	cb.image = image;
	cb.image_size = image_size;
	cb.orig_pad_cb = rd64(pad_slot);
	cb.orig_acquire = offs.onacquire_orig;
	cb.hud = hud;
	cb.visual_magic = visual_pages && !visual_failed ? LEONIDA_VISUAL_MAGIC : 0;
	dbg_write(PID, CTRL_ADDR, &cb, sizeof(cb));

	/* Write the matched runtime GameOffsets table and loader-resolved globals into ViceMenu. */
	dbg_write(PID, image + MENU_SYM_g_offs, &offs, (int)sizeof(offs));
	put64(image + MENU_SYM_g_orig, cb.orig_pad_cb);
	put64(image + MENU_SYM_g_args, CTRL_ADDR);
	put64(image + MENU_SYM_g_fnGettimeofday, fn_gettimeofday);
	put64(image + MENU_SYM_g_fnUtcToLocal, fn_utc_to_local);
	put64(image + MENU_SYM_g_acq_orig, offs.onacquire_orig);

	/* Hook 1: pad callback. */
	put64(pad_slot, image + MENU_SYM_pad_hook);

	/* Hook 2: OnAcquire. */
	put64(offs.onacquire_slot, image + MENU_SYM_acq_hook);

	/* Hook 3: `call native_lock` in PLAYER_PED_ID -> trampoline -> script_hook. */
	/* T+0:  push rdi; call [rip+0x39] (-> T+0x40 = script_hook); pop rdi; jmp native_lock */
	uint8_t stub[13] = {0x57, 0xff, 0x15, 0x39, 0x00, 0x00, 0x00, 0x5f, 0xe9};
	int32_t rel = (int32_t)(offs.native_lock - (tramp + sizeof(stub)));
	memcpy(stub + 9, &rel, sizeof(rel));
	dbg_write(PID, tramp, stub, sizeof(stub));
	put64(tramp + 0x40, image + MENU_SYM_script_hook);
	rel = (int32_t)(tramp - (offs.nat_PLAYER_PED_ID + (uint64_t)ppid_site + 5));
	dbg_write(PID, offs.nat_PLAYER_PED_ID + (uint64_t)ppid_site + 1, &rel, sizeof(rel));

	LOG("Vice Custom Mod installed: L3 + Square");
	if (hud)
		notify("Vice Custom Mod loaded!\nPress L3 + Square");
	else
		notify("Vice Custom Mod loaded (HUD not ready - load into Story Mode first)");
	return 0;
}
