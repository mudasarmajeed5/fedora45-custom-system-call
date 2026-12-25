#ifndef _UAPI_LINUX_FAMILY_USAGE_H   /* header guard: skip if already included */
#define _UAPI_LINUX_FAMILY_USAGE_H
#include <linux/types.h>               /* defines __u32 and __u64 */

struct family_usage_info {
	__u32 nr_processes;   /* root + all descendants */
	__u32 nr_threads;     /* all threads of those processes */
	__u64 rss_kb;         /* resident memory in KiB, summed once per process */
};
#endif
