/* famgui.c - GTK4 window showing the process tree with family_usage totals */
#define _GNU_SOURCE
#include <gtk/gtk.h>
#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

struct family_usage_info {          /* must match the kernel header exactly */
	uint32_t nr_processes;
	uint32_t nr_threads;
	uint64_t rss_kb;
};
struct proc {
	int pid, ppid;
	char comm[32];
	struct family_usage_info f;
};
enum { C_NAME, C_PID, C_PROCS, C_THR, C_RSS, N_COLS };   /* table columns */

static struct proc *P;
static int n, cap;
static long nr;                     /* syscall number, from env FAMILY_NR */
static GtkTreeStore *store;         /* the data behind the table */
static GtkWidget *view;             /* the table widget */

static void scan(void)              /* same /proc scan as the terminal tool */
{
	DIR *d = opendir("/proc");
	struct dirent *e;
	n = 0;
	while (d && (e = readdir(d))) {
		if (!isdigit((unsigned char)e->d_name[0]))
			continue;
		char path[300], buf[512];
		snprintf(path, sizeof path, "/proc/%s/stat", e->d_name);
		FILE *fp = fopen(path, "r");
		if (!fp)
			continue;
		size_t len = fread(buf, 1, sizeof buf - 1, fp);
		fclose(fp);
		buf[len] = 0;
		char *l = strchr(buf, '('), *r = strrchr(buf, ')');
		if (!l || !r)
			continue;
		struct proc pr = {0};
		pr.pid = atoi(buf);
		size_t cl = (size_t)(r - l - 1);
		if (cl >= sizeof pr.comm)
			cl = sizeof pr.comm - 1;
		memcpy(pr.comm, l + 1, cl);
		char state;
		sscanf(r + 2, "%c %d", &state, &pr.ppid);
		if (pr.pid == 2 || pr.ppid == 2)
			continue;               /* hide kernel threads */
		syscall(nr, pr.pid, &pr.f);  /* THE NEW SYSCALL (fields stay 0 on failure) */
		if (n == cap) {
			cap = cap ? cap * 2 : 256;
			P = realloc(P, cap * sizeof *P);
		}
		P[n++] = pr;
	}
	if (d)
		closedir(d);
}

static void add(int i, GtkTreeIter *parent)      /* add one row, then its children under it */
{
	GtkTreeIter it;
	gtk_tree_store_append(store, &it, parent);
	gtk_tree_store_set(store, &it,
			   C_NAME, P[i].comm, C_PID, P[i].pid,
			   C_PROCS, P[i].f.nr_processes, C_THR, P[i].f.nr_threads,
			   C_RSS, (guint64)P[i].f.rss_kb, -1);
	for (int k = 0; k < n; k++)
		if (P[k].ppid == P[i].pid)
			add(k, &it);
}

static void refresh(void)
{
	scan();
	gtk_tree_store_clear(store);
	for (int i = 0; i < n; i++) {
		int has_parent = 0;
		for (int k = 0; k < n; k++)
			if (P[k].pid == P[i].ppid)
				has_parent = 1;
		if (!has_parent)
			add(i, NULL);           /* roots: processes whose parent is not listed */
	}
	gtk_tree_view_expand_all(GTK_TREE_VIEW(view));
}

static void on_click(GtkButton *b, gpointer d) { refresh(); }

static void activate(GtkApplication *app, gpointer d)
{
	GtkWidget *win = gtk_application_window_new(app);
	gtk_window_set_title(GTK_WINDOW(win), "Family usage");
	gtk_window_set_default_size(GTK_WINDOW(win), 760, 540);

	GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
	GtkWidget *btn = gtk_button_new_with_label("Refresh");
	g_signal_connect(btn, "clicked", G_CALLBACK(on_click), NULL);

	store = gtk_tree_store_new(N_COLS, G_TYPE_STRING, G_TYPE_INT,
				   G_TYPE_UINT, G_TYPE_UINT, G_TYPE_UINT64);
	view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
	const char *head[N_COLS] = { "Process", "PID", "Procs", "Threads", "RSS (KiB)" };
	for (int c = 0; c < N_COLS; c++) {
		GtkCellRenderer *r = gtk_cell_renderer_text_new();
		GtkTreeViewColumn *col =
			gtk_tree_view_column_new_with_attributes(head[c], r, "text", c, NULL);
		gtk_tree_view_append_column(GTK_TREE_VIEW(view), col);
	}
	GtkWidget *sw = gtk_scrolled_window_new();
	gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sw), view);
	gtk_widget_set_vexpand(sw, TRUE);

	gtk_box_append(GTK_BOX(box), btn);
	gtk_box_append(GTK_BOX(box), sw);
	gtk_window_set_child(GTK_WINDOW(win), box);
	refresh();
	gtk_window_present(GTK_WINDOW(win));
}

int main(int argc, char **argv)
{
	const char *s = getenv("FAMILY_NR");
	if (!s) {
		fprintf(stderr, "usage: FAMILY_NR=<your number> %s\n", argv[0]);
		return 1;
	}
	nr = atol(s);
	GtkApplication *app = gtk_application_new("local.famgui", 0);
	g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
	int rc = g_application_run(G_APPLICATION(app), 1, argv);   /* pass only argv[0] */
	g_object_unref(app);
	return rc;
}
