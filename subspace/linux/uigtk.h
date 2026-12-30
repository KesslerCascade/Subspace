#pragma once

#include <cxui.h>

#include <gtk/gtk.h>

/// The widget with everything in the active window below its title bar, NULL if no window is active
GtkWidget* uiActiveContent(void);

/// Physical pixels for each of GTK's logical ones
float32 uiGtkScale(GtkWidget* w);
