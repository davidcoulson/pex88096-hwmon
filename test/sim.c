#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define __iomem
#define BIT(n) (1u << (n))
#define U32_MAX 0xffffffffu
#define ARRAY_SIZE(a) (sizeof(a) / sizeof(*(a)))
#define DIV_ROUND_CLOSEST(a, b) (((a) + (b) / 2) / (b))
#define time_after_eq(a, b) ((long)((a) - (b)) >= 0)
#define msecs_to_jiffies(m) (m)
#define PCI_D0 0
#define PCI_COMMAND 4
#define PCI_COMMAND_MEMORY 2
#define PCI_COMMAND_MASTER 4
#define dev_err(d, ...) ((void)(d))
typedef uint32_t u32; typedef uint16_t u16;
struct device { int x; }; struct pci_dev { struct device dev; int current_state; };
struct mutex { int x; };
enum hwmon_sensor_types { hwmon_chip, hwmon_temp };
enum { hwmon_chip_update_interval, hwmon_temp_input };
static unsigned long jiffies = 100000;
static char bar[32]; static void *drv;
static void *dev_get_drvdata(struct device *d) { return drv; }
static void mutex_lock(struct mutex *m) { } static void mutex_unlock(struct mutex *m) { }
/* the simulated switch */
static u32 diag, lo, hi, ctl, status; static int key, writes, wrong;
static int step, dead_at, dead_for, lost_at;
static bool offline, dead, off_in_sleep, dead_in_sleep, stuck_addr, no_restore, no_axi;
static const u32 keys[] = { 4, 11, 2, 7, 13 };
static bool pci_channel_offline(struct pci_dev *p) { return offline; }
static int pci_read_config_word(struct pci_dev *p, int r, u16 *v) { *v = 2; return 0; }
static void msleep(int ms) { jiffies += ms; offline |= off_in_sleep; dead |= dead_in_sleep; }
/* Count every register access; the switch is silent for dead_for of them from dead_at on. */
static bool silent(void) { step++; return dead || (dead_at && step >= dead_at && step < dead_at + dead_for); }
static u32 readl(const char *a) {
	if (silent()) return U32_MAX;
	switch (a - bar) {
	case 0x08: return diag;
	case 0x14: return lo;
	case 0x18: return hi;
	case 0x10: if (!(diag & 0x10)) return 0;
		return lo == 0xfff00000 ? 0xc0101000 : lo == 0xffe78504 ? ctl : lo == 0xffe78538 ? status : 0;
	} return 0;
}
static void writel(u32 v, char *a) {
	writes++; if (silent()) return;
	if (step == lost_at && (a - bar == 0x14 || a - bar == 0x18)) return;
	switch (a - bar) {
	case 0x04: if (!v) { key = 0; diag &= ~0x80u; } else if (key < 5 && v == keys[key]) { if (++key == 5) diag |= 0x80; } else key = 0; break;
	case 0x08: if (diag & 0x80) diag = v | 0x80; if (no_axi) diag &= ~0x10u; break;
	case 0x14: if (!(stuck_addr && v == 0xffe78504)) lo = v; break;
	case 0x18: hi = v; break;
	case 0x10: if (lo != 0xffe78504) wrong++; else if (!(no_restore && v == 0x000653e8)) ctl = v; break;
	}
}
#include "body.h"
static struct pci_dev pd; static struct pex_temp d; static struct device dv; static long val;
static void reset(void) {
	diag = 0x40; lo = 0x1234; hi = 5; ctl = TEMP_IDLE; status = 65 * 128; key = writes = step = dead_at = dead_for = lost_at = 0;
	offline = dead = off_in_sleep = dead_in_sleep = stuck_addr = no_restore = no_axi = false;
	d = (struct pex_temp){ .pdev = &pd, .bar = bar }; drv = &d; val = -1;
}
static int rd(void) { return pex_read(&dv, hwmon_temp, hwmon_temp_input, 0, &val); }
static void clean(void) { assert(diag == 0x40 && lo == 0x1234 && hi == 5 && ctl == TEMP_IDLE && !d.fault); }
static void latched(void) { int w = writes; jiffies += 99999; offline = dead = false; assert(rd() == -EIO && writes == w); }
int main(void) {
	reset(); assert(!rd() && val == 65000); clean();
	int w = writes; assert(!rd() && writes == w); jiffies += 30001; assert(!rd() && writes > w); clean();  /* cache */
	reset(); ctl = TEMP_SAMPLE; assert(rd() == -EBUSY && ctl == TEMP_SAMPLE && diag == 0x40); /* may be someone else's sample */
	reset(); ctl = 7; assert(rd() == -EBUSY && ctl == 7 && lo == 0x1234 && diag == 0x40); /* someone else's setup */
	reset(); dead = true; assert(rd() == -ENODEV && !writes);
	dead = false; assert(rd() == -ENODEV && !writes);                           /* failure is cached */
	jiffies += 30001; assert(!rd()); clean();
	reset(); lo = U32_MAX; assert(rd() == -ENODEV && !writes);
	reset(); no_axi = true; assert(rd() == -EIO); clean();
	reset(); stuck_addr = true; assert(rd() != 0 && ctl == TEMP_IDLE && diag == 0x40);
	reset(); status = 0; assert(rd() == -EIO); clean();
	reset(); no_restore = true; assert(rd() == -EIO && d.fault); latched();
	reset(); off_in_sleep = true; assert(rd() == -ENODEV && d.fault); latched();
	reset(); dead_in_sleep = true; assert(rd() == -EIO && d.fault); latched();
	reset(); assert(!rd()); int steps = step, cases = 0;
	for (int n = 1; n <= steps; n++)
		for (int k = 0; k <= 4; k++) {                                      /* k = 0: one lost address write */
			reset();
			if (k) { dead_at = n; dead_for = k == 4 ? 1 << 30 : k; } else lost_at = n;
			int ret = rd(); cases++;
			bool dirty = diag != 0x40 || lo != 0x1234 || hi != 5 || ctl != TEMP_IDLE;
			assert(!(ret == 0 && (dirty || val != 65000)));             /* success means correct and restored */
			assert(!dirty || d.fault);                                  /* anything left changed stops sampling */
			if (diag != 0x40 || ctl != TEMP_IDLE) {                     /* and a reload does not touch it */
				u32 c = ctl, g = diag; dead_at = lost_at = 0;
				d = (struct pex_temp){ .pdev = &pd, .bar = bar };
				assert(rd() == -EBUSY && ctl == c && (g & 0x90 ? diag == g : diag == 0x40));
			}
		}
	printf("%d injected faults, ", cases);
	assert(!wrong);                                                             /* never wrote to another register */
	puts("sim ok"); return 0;
}
