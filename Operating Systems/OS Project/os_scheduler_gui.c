#include <gtk/gtk.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "project.h"

// Global Widgets
GtkWidget *process_view, *ready_list, *blocked_list;
GtkWidget *mutex_labels[3], *memory_grid, *log_view, *dashboard_label;
GtkTextBuffer *log_buffer;
GtkComboBoxText *scheduler_dropdown;
GtkEntry *quantum_entry;
pthread_t scheduler_thread;
bool is_simulation_running = false;
int clock_cycle = 0;
int process_count = 0;

// Function to update the dashboard
void update_dashboard(const char *scheduler) {
    char dashboard_text[256];
    sprintf(dashboard_text, "Clock Cycle: %d\nScheduler: %s\nActive Processes: %d\n", clock_cycle, scheduler, processCount);
    gtk_label_set_text(GTK_LABEL(dashboard_label), dashboard_text);
}

// Function to update the log panel
void update_log(const char *message) {
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(log_buffer, &end);
    gtk_text_buffer_insert(log_buffer, &end, message, -1);
}

// Function to update the process table
void update_process_table() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(process_view));
    gtk_text_buffer_set_text(buffer, "", -1);

    for (int i = 0; i < processCount; i++) {
        PCB *proc = &processes[i];
        char line[256];
        snprintf(line, sizeof(line), "PID: %d | State: %s | Priority: %d | PC: %d | Bounds: [%d-%d]\n",
                 proc->pid,
                 (proc->state == NEW) ? "NEW" : (proc->state == READY) ? "READY" : (proc->state == RUNNING) ? "RUNNING" : (proc->state == BLOCKED) ? "BLOCKED" : "TERMINATED",
                 proc->priority,
                 proc->programCounter,
                 proc->lowerBound,
                 proc->instructionUpperBound);
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(buffer, &end);
        gtk_text_buffer_insert(buffer, &end, line, -1);
    }
}

// Start button callback
static void start_simulation(GtkWidget *widget, gpointer data) {
    if (is_simulation_running) return;
    is_simulation_running = true;
    const char *scheduler = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(scheduler_dropdown));
    const char *quantum_text = gtk_entry_get_text(GTK_ENTRY(quantum_entry));

    if (strcmp(scheduler, "Round Robin") == 0 && strlen(quantum_text) > 0) {
        TIME_QUANTUM_RR = atoi(quantum_text);
    }

    update_dashboard(scheduler);
    update_log("Simulation started...\n");

    // Create a separate thread for the scheduler
    pthread_create(&scheduler_thread, NULL, (void *(*)(void *))schedule, (void *)scheduler);
}

// Periodic UI updater
gboolean periodic_update(gpointer data) {
    if (is_simulation_running) {
        update_dashboard(gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(scheduler_dropdown)));
        update_log("Clock tick...\n");
        update_process_table();
        clock_cycle++;
    }
    return TRUE;
}

// Create the scheduler control panel
GtkWidget* create_scheduler_panel() {
    GtkWidget *frame = gtk_frame_new("Scheduler Control");
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);

    scheduler_dropdown = GTK_COMBO_BOX_TEXT(gtk_combo_box_text_new());
    gtk_combo_box_text_append_text(scheduler_dropdown, "FCFS");
    gtk_combo_box_text_append_text(scheduler_dropdown, "Round Robin");
    gtk_combo_box_text_append_text(scheduler_dropdown, "MLFQ");

    quantum_entry = GTK_ENTRY(gtk_entry_new());
    gtk_entry_set_placeholder_text(quantum_entry, "Quantum (RR only)");

    GtkWidget *start_btn = gtk_button_new_with_label("Start");
    g_signal_connect(start_btn, "clicked", G_CALLBACK(start_simulation), NULL);

    gtk_box_pack_start(GTK_BOX(box), GTK_WIDGET(scheduler_dropdown), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), GTK_WIDGET(quantum_entry), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), start_btn, FALSE, FALSE, 0);

    gtk_container_add(GTK_CONTAINER(frame), box);
    return frame;
}

// Create the main dashboard
GtkWidget* create_dashboard() {
    dashboard_label = gtk_label_new("Dashboard\nClock Cycle: 0\nScheduler: None\nActive Processes: 0\n");
    GtkWidget *frame = gtk_frame_new("Main Dashboard");
    gtk_container_add(GTK_CONTAINER(frame), dashboard_label);
    return frame;
}

// Create the log panel
GtkWidget* create_log_panel() {
    GtkWidget *frame = gtk_frame_new("Execution Log");
    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    log_view = gtk_text_view_new();
    log_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(log_view));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(log_view), FALSE);
    gtk_container_add(GTK_CONTAINER(scrolled_window), log_view);
    gtk_container_add(GTK_CONTAINER(frame), scrolled_window);
    return frame;
}

// Create the process table
GtkWidget* create_process_table() {
    GtkWidget *frame = gtk_frame_new("Process Table");
    GtkWidget *view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view), FALSE);
    gtk_container_add(GTK_CONTAINER(frame), view);
    process_view = view;
    return frame;
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Scheduler GUI");
    gtk_window_set_default_size(GTK_WINDOW(window), 1200, 800);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *main_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(main_grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(main_grid), 10);
    gtk_container_add(GTK_CONTAINER(window), main_grid);

    gtk_grid_attach(GTK_GRID(main_grid), create_scheduler_panel(), 0, 0, 2, 1);
    gtk_grid_attach(GTK_GRID(main_grid), create_dashboard(), 2, 0, 2, 1);
    gtk_grid_attach(GTK_GRID(main_grid), create_process_table(), 0, 1, 2, 1);
    gtk_grid_attach(GTK_GRID(main_grid), create_log_panel(), 2, 2, 2, 1);

    g_timeout_add(1000, periodic_update, NULL);

    gtk_widget_show_all(window);
    gtk_main();

    return 0;
}
