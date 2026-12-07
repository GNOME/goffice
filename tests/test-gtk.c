/*
 * test-gtk.c:  Tests for the goffice Gtk widgets and helpers.
 *
 * Most of the module needs a display connection; those tests are skipped
 * (with a message) when gtk_init_check() fails.  t2005-gtk-xvfb.pl supplies
 * a virtual display and insists that they actually run.  The color groups
 * and the url helpers work without a display; t2004-gtk-headless.pl runs
 * those.  The widgets are only created, configured, realized and
 * destroyed; no events are synthesized.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) version 3.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301
 * USA.
 */

#include <goffice/goffice-config.h>
#include <goffice/goffice.h>

#ifdef GOFFICE_WITH_GTK
#include <goffice/gtk/goffice-gtk.h>
#include <goffice/gtk/go-selector.h>
#include <goffice/gtk/go-color-selector.h>
#include <goffice/gtk/go-gradient-selector.h>
#include <goffice/gtk/go-line-selector.h>
#include <goffice/gtk/go-pattern-selector.h>
#include <goffice/gtk/go-marker-selector.h>
#include <goffice/gtk/go-palette.h>
#include <goffice/gtk/go-color-palette.h>
#include <goffice/gtk/go-color-group.h>
#include <goffice/gtk/go-combo-box.h>
#include <goffice/gtk/go-combo-color.h>
#include <goffice/gtk/go-combo-pixmaps.h>
#include <goffice/gtk/go-optionmenu.h>
#include <goffice/gtk/go-calendar-button.h>
#include <goffice/gtk/go-arrow-sel.h>
#include <goffice/gtk/go-rotation-sel.h>
#include <goffice/gtk/go-3d-rotation-sel.h>
#include <goffice/gtk/go-charmap-sel.h>
#include <goffice/gtk/go-locale-sel.h>
#include <goffice/gtk/go-math-editor.h>
#include <goffice/gtk/go-format-sel.h>
#include <goffice/gtk/go-font-sel.h>
#include <goffice/gtk/go-font-sel-dialog.h>
#include <goffice/gtk/go-action-combo-color.h>
#include <goffice/gtk/go-action-combo-pixmaps.h>
#include <goffice/gtk/go-action-combo-stack.h>
#include <goffice/gtk/go-action-combo-text.h>
#include <goffice/gtk/go-graph-widget.h>
#include <goffice/graph/goffice-graph.h>
#include <goffice/utils/go-editor.h>
#include <goffice/utils/go-style.h>
#include <goffice/app/go-doc.h>
#endif

#include <math.h>
#include <string.h>

static int failures;
static int skips;
static gboolean have_display = FALSE;

/* ------------------------------------------------------------------------- */

static void
check (gboolean ok, const char *what)
{
	if (!ok) {
		g_printerr ("FAIL: %s\n", what);
		failures++;
	}
}

#define CHECK(cond) check ((cond) ? TRUE : FALSE, #cond)

static void
skip (const char *what)
{
	skips++;
	g_print ("test-gtk: skipped %s\n", what);
}

#ifdef GOFFICE_WITH_GTK

static int expected_criticals;

static void
count_critical (G_GNUC_UNUSED const gchar *domain,
		G_GNUC_UNUSED GLogLevelFlags level,
		G_GNUC_UNUSED const gchar *message,
		G_GNUC_UNUSED gpointer user_data)
{
	expected_criticals++;
}

/* Run an expression that is expected to log exactly one critical and
 * keep it from being fatal.  */
#define EXPECT_CRITICAL(expr)						\
	do {								\
		GLogFunc old_handler;					\
		GLogLevelFlags old_fatal;				\
		int old_criticals = expected_criticals;			\
									\
		old_fatal = g_log_set_always_fatal (G_LOG_FATAL_MASK);	\
		old_handler = g_log_set_default_handler (count_critical, NULL); \
		(void)(expr);						\
		g_log_set_default_handler (old_handler, NULL);		\
		g_log_set_always_fatal (old_fatal);			\
		g_assert (expected_criticals - old_criticals == 1);	\
	} while (0)

/* ------------------------------------------------------------------------- */
/* Widget plumbing                                                           */
/* ------------------------------------------------------------------------- */

static void
pump_events (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration ();
}

/* Package @w in a toplevel, let it be realized and drawn, then destroy
 * the whole thing.  */
static void
realize_and_destroy (GtkWidget *w)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), w);
	gtk_widget_show_all (win);
	gtk_test_widget_wait_for_draw (w);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
show_and_destroy (GtkWidget *w)
{
	gtk_widget_show_all (w);
	pump_events ();
	gtk_widget_destroy (w);
	pump_events ();
}

static gboolean
destroy_widget_cb (gpointer data)
{
	gtk_widget_destroy (GTK_WIDGET (data));
	return FALSE;
}

static GdkPixbuf *
make_pixbuf (guint32 rgba)
{
	GdkPixbuf *pb = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, 16, 16);

	gdk_pixbuf_fill (pb, rgba);
	return pb;
}

/* ------------------------------------------------------------------------- */
/* Display independent tests                                                 */
/* ------------------------------------------------------------------------- */

static void
test_color_group (void)
{
	GOColorGroup *cg;

	cg = go_color_group_fetch ("test-gtk-group", NULL);
	CHECK (cg != NULL);
	if (cg == NULL)
		return;

	CHECK (go_color_group_find ("test-gtk-group", NULL) == cg);
	CHECK (go_color_group_find ("test-gtk-no-such-group", NULL) == NULL);

	go_color_group_add_color (cg, GO_COLOR_RED);
	go_color_group_add_color (cg, GO_COLOR_GREEN);
	CHECK (cg->history[GO_COLOR_GROUP_HISTORY_SIZE - 1] == GO_COLOR_GREEN);
	CHECK (cg->history[GO_COLOR_GROUP_HISTORY_SIZE - 2] == GO_COLOR_RED);
}

static void
test_url_helpers (void)
{
	char *name = g_strdup_printf ("%s/test-gtk-nonexisting-%u",
				      g_get_tmp_dir (), g_random_int ());
	char *uri = g_filename_to_uri (name, NULL, NULL);

	CHECK (!go_gtk_url_is_writeable (NULL, NULL, TRUE));
	CHECK (!go_gtk_url_is_writeable (NULL, "", TRUE));
	if (uri != NULL)
		CHECK (go_gtk_url_is_writeable (NULL, uri, TRUE));

	g_free (uri);
	g_free (name);
}

/* ------------------------------------------------------------------------- */
/* Helper functions from goffice-gtk.c                                       */
/* ------------------------------------------------------------------------- */

static void
test_helpers (void)
{
	GtkWidget *w, *win, *dlg;
	GdkPixbuf *pb;

	/* Buttons.  */
	w = go_gtk_button_build_with_stock ("_OK", "gtk-ok");
	CHECK (GTK_IS_BUTTON (w));
	gtk_button_clicked (GTK_BUTTON (w));
	gtk_widget_destroy (w);

	G_GNUC_BEGIN_IGNORE_DEPRECATIONS
	w = go_gtk_button_new_with_stock ("_Cancel", "gtk-cancel");
	G_GNUC_END_IGNORE_DEPRECATIONS
	CHECK (GTK_IS_BUTTON (w));
	gtk_widget_destroy (w);

	/* Image menu item.  */
	w = go_image_menu_new ("Label",
			       gtk_image_new_from_icon_name ("gtk-ok",
							     GTK_ICON_SIZE_MENU));
	CHECK (GTK_IS_MENU_ITEM (w));
	gtk_widget_destroy (w);

	/* Widget replacement.  */
	w = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
	win = gtk_label_new ("victim");
	dlg = gtk_label_new ("replacement");
	gtk_box_pack_start (GTK_BOX (w), win, TRUE, TRUE, 0);
	go_gtk_widget_replace (win, dlg);
	CHECK (gtk_widget_get_parent (dlg) == w);
	gtk_widget_destroy (w);

	/* Grid row removal.  */
	w = gtk_grid_new ();
	gtk_grid_attach (GTK_GRID (w), gtk_label_new ("a"), 0, 0, 1, 1);
	gtk_grid_attach (GTK_GRID (w), gtk_label_new ("b"), 0, 2, 1, 1);
	go_gtk_grid_remove_row (GTK_GRID (w), 0);
	gtk_widget_destroy (w);

	/* Focus handling.  */
	w = gtk_entry_new ();
	go_gtk_widget_disable_focus (w);
	CHECK (!gtk_widget_get_can_focus (w));
	gtk_widget_destroy (w);

	/* Transiency.  */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	dlg = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	go_gtk_window_set_transient (GTK_WINDOW (win), GTK_WINDOW (dlg));
	CHECK (gtk_window_get_transient_for (GTK_WINDOW (dlg)) ==
	       GTK_WINDOW (win));

	w = gtk_dialog_new ();
	go_gtk_nonmodal_dialog (GTK_WINDOW (win), GTK_WINDOW (w));
	CHECK (gtk_window_get_transient_for (GTK_WINDOW (w)) ==
	       GTK_WINDOW (win));
	gtk_widget_destroy (w);
	gtk_widget_destroy (dlg);
	gtk_widget_destroy (win);

	/* Label/target relation.  */
	w = gtk_label_new ("Name");
	win = gtk_entry_new ();
	go_atk_setup_label (w, win);
	gtk_widget_destroy (w);
	gtk_widget_destroy (win);

	/* Enter activates the default.  */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	w = gtk_entry_new ();
	go_gtk_editable_enters (GTK_WINDOW (win), w);
	gtk_widget_destroy (w);
	gtk_widget_destroy (win);

	/* Icon lookup.  */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	pb = go_gtk_widget_render_icon_pixbuf (win, "gtk-missing-image",
					       GTK_ICON_SIZE_MENU);
	if (pb != NULL)
		g_object_unref (pb);
	pb = go_gtk_widget_render_icon_pixbuf (win, "gtk-ok",
					       GTK_ICON_SIZE_BUTTON);
	if (pb != NULL)
		g_object_unref (pb);
	gtk_widget_destroy (win);

	/* Non-modal notices reuse one widget.  */
	{
		GtkWidget *ref = NULL;

		go_gtk_notice_nonmodal_dialog (NULL, &ref, GTK_MESSAGE_INFO,
					       "notice %d", 1);
		CHECK (ref != NULL);
		go_gtk_notice_nonmodal_dialog (NULL, &ref, GTK_MESSAGE_INFO,
					       "notice two");
		CHECK (ref != NULL);
		if (ref != NULL)
			gtk_widget_destroy (ref);
		CHECK (ref == NULL);
	}

	/* Dialog helpers.  */
	{
		GtkWidget *dialog = gtk_dialog_new ();
		GtkWidget *button;

		button = go_gtk_dialog_add_button (GTK_DIALOG (dialog),
						   "_Apply", "gtk-apply",
						   GTK_RESPONSE_APPLY);
		CHECK (GTK_IS_BUTTON (button));
		go_dialog_guess_alternative_button_order (GTK_DIALOG (dialog));

		g_idle_add (destroy_widget_cb, dialog);
		CHECK (go_gtk_dialog_run (GTK_DIALOG (dialog), NULL) ==
		       GTK_RESPONSE_NONE);
	}

	/* Style contexts.  */
	{
		GtkStyleContext *parent, *context;

		win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
		_go_gtk_widget_add_css_provider (win);
		parent = gtk_widget_get_style_context (win);
		context = go_style_context_from_selector (parent, "button");
		CHECK (context != NULL);
		if (context != NULL)
			g_object_unref (context);
		context = go_style_context_from_selector (NULL, "label");
		CHECK (context != NULL);
		if (context != NULL)
			g_object_unref (context);
		gtk_widget_destroy (win);
	}
}

/* ------------------------------------------------------------------------- */
/* GtkBuilder based helpers                                                  */
/* ------------------------------------------------------------------------- */

#define TEST_UI								\
	"<interface>"							\
	"  <object class='GtkWindow' id='win'>"				\
	"    <child>"							\
	"      <object class='GtkBox' id='box'>"			\
	"        <child><object class='GtkComboBoxText' id='combo'/></child>" \
	"        <child><object class='GtkButton' id='b0'>" \
	"          <property name='label'>B0</property>" \
	"        </object></child>" \
	"        <child><object class='GtkButton' id='b1'>" \
	"          <property name='label'>B1</property>" \
	"        </object></child>" \
	"        <child><object class='GtkRadioButton' id='r0'>"	\
	"          <property name='label'>One</property>"		\
	"        </object></child>"					\
	"        <child><object class='GtkRadioButton' id='r1'>"	\
	"          <property name='group'>r0</property>"		\
	"          <property name='label'>Two</property>"		\
	"        </object></child>"					\
	"      </object>"						\
	"    </child>"							\
	"  </object>"							\
	"</interface>"

static void
cb_builder_clicked (G_GNUC_UNUSED GtkWidget *w, gpointer data)
{
	(*(int *) data)++;
}

static void
cb_builder_clicked_swapped (gpointer data, G_GNUC_UNUSED GtkWidget *w)
{
	(*(int *) data)++;
}

static void
test_builder (void)
{
	GtkBuilder *gui = go_gtk_builder_load ("data:" TEST_UI, NULL, NULL);
	const char *group[] = { "r0", "r1", NULL };
	GtkWidget *win, *r1;
	GtkComboBox *combo;
	gulong id1, id2;
	int hits = 0;

	CHECK (gui != NULL);
	if (gui == NULL)
		return;

	win = go_gtk_builder_get_widget (gui, "win");
	CHECK (win != NULL);
	CHECK (go_gtk_builder_get_widget (gui, "no-such-widget") == NULL);

	combo = go_gtk_builder_combo_box_init_text (gui, "combo");
	CHECK (combo != NULL);
	if (combo != NULL) {
		go_gtk_combo_box_append_text (combo, "First");
		go_gtk_combo_box_append_text (combo, "Second");
		go_gtk_combo_box_remove_text (combo, 0);
	}

	id1 = go_gtk_builder_signal_connect (gui, "b0", "clicked",
					     G_CALLBACK (cb_builder_clicked),
					     &hits);
	id2 = go_gtk_builder_signal_connect_swapped (gui, "b1", "clicked",
						     G_CALLBACK (cb_builder_clicked_swapped),
						     &hits);
	CHECK (id1 != 0);
	CHECK (id2 != 0);

	{
		GtkWidget *b0 = go_gtk_builder_get_widget (gui, "b0");
		GtkWidget *b1 = go_gtk_builder_get_widget (gui, "b1");

		g_signal_emit_by_name (b0, "clicked");
		g_signal_emit_by_name (b1, "clicked");
		CHECK (hits == 2);
	}

	r1 = go_gtk_builder_get_widget (gui, "r1");

	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (r1), TRUE);
	CHECK (go_gtk_builder_group_value (gui, group) == 1);

	G_GNUC_BEGIN_IGNORE_DEPRECATIONS
	{
		GtkBuilder *gui2 = go_gtk_builder_new ("data:" TEST_UI, NULL, NULL);

		CHECK (gui2 != NULL);
		if (gui2 != NULL)
			g_object_unref (gui2);
	}
	G_GNUC_END_IGNORE_DEPRECATIONS

	g_object_unref (gui);
}

/* ------------------------------------------------------------------------- */
/* Selectors and palettes                                                    */
/* ------------------------------------------------------------------------- */

static void
test_selectors (void)
{
	GtkWidget *sel;
	gboolean is_auto = FALSE;

	/* Color selector.  */
	sel = go_selector_new_color (GO_COLOR_RED, GO_COLOR_BLUE, "test-gtk-selector");
	CHECK (GO_IS_SELECTOR (sel));
	if (GO_IS_SELECTOR (sel)) {
		CHECK (go_color_selector_get_color (GO_SELECTOR (sel), &is_auto) ==
		       GO_COLOR_RED);
		CHECK (go_color_selector_set_color (GO_SELECTOR (sel), GO_COLOR_GREEN));
		CHECK (go_color_selector_get_color (GO_SELECTOR (sel), NULL) ==
		       GO_COLOR_GREEN);
		go_color_selector_set_allow_alpha (GO_SELECTOR (sel), TRUE);
		CHECK (go_selector_get_user_data (GO_SELECTOR (sel)) != NULL);
		CHECK (go_selector_get_active (GO_SELECTOR (sel), &is_auto) >= 0);
		go_selector_update_swatch (GO_SELECTOR (sel));
		go_selector_activate (GO_SELECTOR (sel));
	}
	realize_and_destroy (sel);

	/* Gradient selector.  */
	sel = go_selector_new_gradient (GO_GRADIENT_W_TO_E,
					GO_GRADIENT_N_TO_S);
	CHECK (GO_IS_SELECTOR (sel));
	if (GO_IS_SELECTOR (sel))
		go_gradient_selector_set_colors (GO_SELECTOR (sel),
						 GO_COLOR_RED, GO_COLOR_BLUE);
	realize_and_destroy (sel);

	/* Line dash selector.  */
	sel = go_selector_new_line_dash (GO_LINE_SOLID, GO_LINE_DASH);
	CHECK (GO_IS_SELECTOR (sel));
	realize_and_destroy (sel);

	/* Pattern selector.  */
	sel = go_pattern_selector_new (GO_PATTERN_SOLID, GO_PATTERN_GREY75);
	CHECK (GO_IS_SELECTOR (sel));
	if (GO_IS_SELECTOR (sel))
		go_pattern_selector_set_colors (GO_SELECTOR (sel),
						GO_COLOR_RED, GO_COLOR_WHITE);
	realize_and_destroy (sel);

	/* Marker selector.  */
	sel = go_marker_selector_new (GO_MARKER_SQUARE, GO_MARKER_CIRCLE);
	CHECK (GO_IS_SELECTOR (sel));
	if (GO_IS_SELECTOR (sel)) {
		go_marker_selector_set_colors (GO_SELECTOR (sel),
					       GO_COLOR_BLACK, GO_COLOR_RED);
		go_marker_selector_set_shape (GO_SELECTOR (sel), GO_MARKER_DIAMOND);
		go_marker_selector_set_auto_fill (GO_SELECTOR (sel), TRUE);
	}
	realize_and_destroy (sel);
}

static int swatch_renders;

static void
swatch_render_cb (G_GNUC_UNUSED cairo_t *cr,
		  G_GNUC_UNUSED GdkRectangle const *area,
		  G_GNUC_UNUSED int index, G_GNUC_UNUSED gpointer data)
{
	swatch_renders++;
}

static const char *
swatch_tooltip_cb (G_GNUC_UNUSED int index, G_GNUC_UNUSED gpointer data)
{
	return "tooltip";
}

static void
test_palette (void)
{
	GtkWidget *pal = go_palette_new (6, 16.0, 3, swatch_render_cb,
					 swatch_tooltip_cb, &swatch_renders, NULL);
	GtkWidget *swatch;

	CHECK (GO_IS_PALETTE (pal));
	if (!GO_IS_PALETTE (pal)) {
		gtk_widget_destroy (pal);
		return;
	}

	CHECK (go_palette_get_n_swatches (GO_PALETTE (pal)) == 6);
	CHECK (go_palette_get_user_data (GO_PALETTE (pal)) == &swatch_renders);

	swatch = go_palette_swatch_new (GO_PALETTE (pal), 2);
	CHECK (swatch != NULL);
	gtk_widget_destroy (swatch);

	go_palette_show_automatic (GO_PALETTE (pal), 0, "Automatic");
	go_palette_show_custom (GO_PALETTE (pal), "Custom...");

	/* The swatch is a normal widget and draws through the palette's
	 * render callback.  */
	swatch_renders = 0;
	swatch = go_palette_swatch_new (GO_PALETTE (pal), 1);
	realize_and_destroy (swatch);
	CHECK (swatch_renders > 0);

	show_and_destroy (pal);
}

static void
test_color_palette (void)
{
	GOColorGroup *cg = go_color_group_fetch ("test-gtk-color-palette", NULL);
	GtkWidget *pal, *menu;
	GONamedColor named;
	gboolean is_default = FALSE, is_custom = FALSE;

	CHECK (cg != NULL);
	if (cg == NULL)
		return;

	pal = go_color_palette_new ("No color", GO_COLOR_BLUE, cg);
	CHECK (GO_IS_COLOR_PALETTE (pal));
	if (GO_IS_COLOR_PALETTE (pal)) {
		go_color_palette_set_title (GO_COLOR_PALETTE (pal), "Title");
		go_color_palette_set_current_color (GO_COLOR_PALETTE (pal),
						    GO_COLOR_RED);
		CHECK (go_color_palette_get_current_color (GO_COLOR_PALETTE (pal),
							   &is_default,
							   &is_custom) == GO_COLOR_RED);
		go_color_palette_set_color_to_default (GO_COLOR_PALETTE (pal));
		CHECK (go_color_palette_get_current_color (GO_COLOR_PALETTE (pal),
							   &is_default,
							   &is_custom) == GO_COLOR_BLUE);
		CHECK (is_default);
		go_color_palette_set_allow_alpha (GO_COLOR_PALETTE (pal), TRUE);
		go_color_palette_set_group (GO_COLOR_PALETTE (pal), cg);
	}
	realize_and_destroy (pal);

	CHECK (go_color_palette_query (0, &named));
	CHECK (named.name != NULL);

	menu = go_color_palette_make_menu ("No color", GO_COLOR_BLUE, cg,
					   "Custom color", GO_COLOR_RED);
	CHECK (menu != NULL);
	if (menu != NULL)
		show_and_destroy (menu);
}

/* ------------------------------------------------------------------------- */
/* Simple selection widgets                                                  */
/* ------------------------------------------------------------------------- */

static void
test_combo_color (void)
{
	GOColorGroup *cg = go_color_group_fetch ("test-gtk-combo-color", NULL);
	GtkWidget *cc;
	gboolean is_default = FALSE;
	GdkRGBA rgba = { 0, 0, 1, 1 };
	GdkPixbuf *pb;

	CHECK (cg != NULL);
	if (cg == NULL)
		return;

	cc = go_combo_color_new (NULL, "No color", GO_COLOR_BLUE, cg);
	CHECK (cc != NULL);
	if (cc == NULL)
		return;

	CHECK (go_combo_color_get_color (GO_COMBO_COLOR (cc), &is_default) ==
	       GO_COLOR_BLUE);
	CHECK (is_default);

	go_combo_color_set_color (GO_COMBO_COLOR (cc), GO_COLOR_GREEN);
	CHECK (go_combo_color_get_color (GO_COMBO_COLOR (cc), NULL) ==
	       GO_COLOR_GREEN);

	go_combo_color_set_color_to_default (GO_COMBO_COLOR (cc));
	go_combo_color_set_allow_alpha (GO_COMBO_COLOR (cc), TRUE);
	go_combo_color_set_instant_apply (GO_COMBO_COLOR (cc), TRUE);

	go_combo_color_set_color_gdk (GO_COMBO_COLOR (cc), &rgba);
	CHECK (go_combo_color_get_color (GO_COMBO_COLOR (cc), NULL) ==
	       GO_COLOR_BLUE);

	pb = make_pixbuf (0xff0000ffu);
	go_combo_color_set_icon (GO_COMBO_COLOR (cc), pb);
	g_object_unref (pb);

	realize_and_destroy (cc);
}

static void
test_combo_pixmaps (void)
{
	GOComboPixmaps *combo = go_combo_pixmaps_new (2);
	int index = -1;

	CHECK (combo != NULL);
	if (combo == NULL)
		return;

	go_combo_pixmaps_add_element (combo, make_pixbuf (0xff0000ffu), 1, "one");
	go_combo_pixmaps_add_element (combo, make_pixbuf (0x00ff00ffu), 2, "two");

	CHECK (go_combo_pixmaps_select_index (combo, 1));
	CHECK (go_combo_pixmaps_get_selected (combo, &index) == 2);
	CHECK (index == 1);
	CHECK (go_combo_pixmaps_select_id (combo, 1));
	CHECK (go_combo_pixmaps_get_selected (combo, NULL) == 1);
	CHECK (go_combo_pixmaps_get_preview (combo) != NULL);
	{
		gboolean ok = TRUE;

		EXPECT_CRITICAL (ok = go_combo_pixmaps_select_index (combo, 5));
		CHECK (!ok);
	}

	go_combo_pixmaps_clear_elements (combo);
	realize_and_destroy (GTK_WIDGET (combo));
}

static void
test_menu_pixmaps (void)
{
	GOMenuPixmaps *menu = go_menu_pixmaps_new (2);

	CHECK (menu != NULL);
	if (menu == NULL)
		return;

	go_menu_pixmaps_add_element (menu, make_pixbuf (0xff0000ffu), 1, "one");
	go_menu_pixmaps_add_element (menu, make_pixbuf (0x00ff00ffu), 2, "two");
	show_and_destroy (GTK_WIDGET (menu));
}

static void
test_option_menu (void)
{
	GtkWidget *om = go_option_menu_build ("One", 1, "Two", 2, NULL);
	GSList *selection = NULL;

	CHECK (GO_IS_OPTION_MENU (om));
	if (!GO_IS_OPTION_MENU (om)) {
		gtk_widget_destroy (om);
		return;
	}

	CHECK (go_option_menu_get_menu (GO_OPTION_MENU (om)) != NULL);
	CHECK (go_option_menu_get_label (GO_OPTION_MENU (om)) != NULL);

	selection = g_slist_append (selection, GINT_TO_POINTER (1));
	go_option_menu_set_history (GO_OPTION_MENU (om), selection);
	CHECK (go_option_menu_get_history (GO_OPTION_MENU (om)) != NULL);
	g_slist_free (selection);

	realize_and_destroy (om);
}

static void
test_calendar_button (void)
{
	GtkWidget *cb = go_calendar_button_new ();
	GDate *date, *out;

	CHECK (cb != NULL);
	if (cb == NULL)
		return;

	CHECK (go_calendar_button_get_calendar (GO_CALENDAR_BUTTON (cb)) != NULL);

	date = g_date_new_dmy (24, G_DATE_DECEMBER, 2026);
	out = g_date_new ();
	go_calendar_button_set_date (GO_CALENDAR_BUTTON (cb), date);
	CHECK (go_calendar_button_get_date (GO_CALENDAR_BUTTON (cb), out));
	CHECK (g_date_compare (date, out) == 0);
	g_date_free (date);
	g_date_free (out);

	realize_and_destroy (cb);
}

static void
test_arrow_sel (void)
{
	GtkWidget *as = go_arrow_sel_new ();
	GOArrow arrow;
	const GOArrow *got;

	CHECK (as != NULL);
	if (as == NULL)
		return;

	CHECK (go_arrow_sel_get_arrow (GO_ARROW_SEL (as)) != NULL);

	go_arrow_init (&arrow, GO_ARROW_KITE, 1.0, 2.0, 3.0);
	go_arrow_sel_set_arrow (GO_ARROW_SEL (as), &arrow);
	got = go_arrow_sel_get_arrow (GO_ARROW_SEL (as));
	CHECK (got != NULL && got->typ == GO_ARROW_KITE);
	CHECK (got != NULL && got->a == 1.0 && got->b == 2.0 && got->c == 3.0);

	realize_and_destroy (as);
}

/* ------------------------------------------------------------------------- */
/* Rotation widgets                                                          */
/* ------------------------------------------------------------------------- */

static void
test_rotation_sel (void)
{
	GtkWidget *rs = go_rotation_sel_new ();

	CHECK (rs != NULL);
	if (rs == NULL)
		return;

	go_rotation_sel_set_rotation (GO_ROTATION_SEL (rs), 45);
	CHECK (go_rotation_sel_get_rotation (GO_ROTATION_SEL (rs)) == 45);
	realize_and_destroy (rs);

	rs = go_rotation_sel_new_full ();
	CHECK (rs != NULL);
	if (rs != NULL) {
		go_rotation_sel_set_rotation (GO_ROTATION_SEL (rs), 90);
		CHECK (go_rotation_sel_get_rotation (GO_ROTATION_SEL (rs)) == 90);
		realize_and_destroy (rs);
	}
}

static double
matrix3x3_diff (const GOMatrix3x3 *a, const GOMatrix3x3 *b)
{
	double e = 0;
	e = fmax (e, fabs (a->a11 - b->a11));
	e = fmax (e, fabs (a->a12 - b->a12));
	e = fmax (e, fabs (a->a13 - b->a13));
	e = fmax (e, fabs (a->a21 - b->a21));
	e = fmax (e, fabs (a->a22 - b->a22));
	e = fmax (e, fabs (a->a23 - b->a23));
	e = fmax (e, fabs (a->a31 - b->a31));
	e = fmax (e, fabs (a->a32 - b->a32));
	e = fmax (e, fabs (a->a33 - b->a33));
	return e;
}

static void
test_3d_rotation_sel (void)
{
	GtkWidget *rs = go_3d_rotation_sel_new ();
	GOMatrix3x3 m, m2;

	CHECK (rs != NULL);
	if (rs == NULL)
		return;

	go_matrix3x3_from_euler (&m, 0.3, 0.4, 0.5);
	go_3d_rotation_sel_set_matrix (GO_3D_ROTATION_SEL (rs), &m);
	go_3d_rotation_sel_get_matrix (GO_3D_ROTATION_SEL (rs), &m2);
	CHECK (matrix3x3_diff (&m, &m2) < 1e-9);

	go_3d_rotation_sel_set_fov (GO_3D_ROTATION_SEL (rs), 30.0);
	CHECK (fabs (go_3d_rotation_sel_get_fov (GO_3D_ROTATION_SEL (rs)) -
		     30.0) < 1e-9);

	/* These must stay in the usual ranges.  */
	{
		double psi = go_3d_rotation_sel_get_psi (GO_3D_ROTATION_SEL (rs));
		double theta = go_3d_rotation_sel_get_theta (GO_3D_ROTATION_SEL (rs));
		double phi = go_3d_rotation_sel_get_phi (GO_3D_ROTATION_SEL (rs));

		CHECK (psi >= -M_PI - 1e-9 && psi <= M_PI + 1e-9);
		CHECK (theta >= -M_PI - 1e-9 && theta <= M_PI + 1e-9);
		CHECK (phi >= -M_PI - 1e-9 && phi <= M_PI + 1e-9);
	}

	realize_and_destroy (rs);
}

/* ------------------------------------------------------------------------- */
/* Editors                                                                   */
/* ------------------------------------------------------------------------- */

static void
test_charmap_sel (void)
{
	GtkWidget *cs = go_charmap_sel_new (GO_CHARMAP_SEL_TO_UTF8);

	CHECK (cs != NULL);
	if (cs == NULL)
		return;

	CHECK (go_charmap_sel_get_encoding (GO_CHARMAP_SEL (cs)) != NULL);
	CHECK (go_charmap_sel_set_encoding (GO_CHARMAP_SEL (cs), "ISO-8859-1"));
	CHECK (g_strcmp0 (go_charmap_sel_get_encoding (GO_CHARMAP_SEL (cs)),
			  "ISO-8859-1") == 0);
	CHECK (!go_charmap_sel_set_encoding (GO_CHARMAP_SEL (cs),
					     "no-such-encoding"));
	go_charmap_sel_get_encoding_name (GO_CHARMAP_SEL (cs), "UTF-8");
	realize_and_destroy (cs);

	cs = go_charmap_sel_new (GO_CHARMAP_SEL_FROM_UTF8);
	CHECK (cs != NULL);
	if (cs != NULL)
		realize_and_destroy (cs);
}

static void
test_locale_sel (void)
{
	GtkWidget *ls = go_locale_sel_new ();
	char *loc;

	CHECK (ls != NULL);
	if (ls == NULL)
		return;

	loc = go_locale_sel_get_locale (GO_LOCALE_SEL (ls));
	CHECK (loc != NULL);
	if (loc != NULL) {
		go_locale_sel_set_locale (GO_LOCALE_SEL (ls), loc);
		go_locale_sel_get_locale_name (GO_LOCALE_SEL (ls), loc);
		g_free (loc);
	}
	CHECK (!go_locale_sel_set_locale (GO_LOCALE_SEL (ls),
					  "no-such-locale-zz"));
	go_locale_sel_set_sensitive (GO_LOCALE_SEL (ls), FALSE);
	go_locale_sel_set_sensitive (GO_LOCALE_SEL (ls), TRUE);

	realize_and_destroy (ls);
}

static void
test_math_editor (void)
{
	GtkWidget *me = go_math_editor_new ();
	char *text;

	CHECK (me != NULL);
	if (me == NULL)
		return;

	go_math_editor_set_itex (GO_MATH_EDITOR (me), "x^2 + 1");
	text = go_math_editor_get_itex (GO_MATH_EDITOR (me));
	CHECK (g_strcmp0 (text, "x^2 + 1") == 0);
	g_free (text);

	go_math_editor_set_inline (GO_MATH_EDITOR (me), TRUE);
	CHECK (go_math_editor_get_inline (GO_MATH_EDITOR (me)));

	go_math_editor_set_mathml (GO_MATH_EDITOR (me), "<math/>");
	CHECK (go_math_editor_get_mathml (GO_MATH_EDITOR (me)) == NULL);

	realize_and_destroy (me);
}

static void
test_format_sel (void)
{
	static const char *const formats[] = {
		"General", "0.00", "#,##0;(#,##0)", "0.00E+00",
		"# ?/?", "0.00%", "m/d/yyyy"
	};
	unsigned i;

	for (i = 0; i < G_N_ELEMENTS (formats); i++) {
		GtkWidget *fs = go_format_sel_new ();
		GOFormat *fmt = go_format_new_from_XL (formats[i]);
		GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);

		CHECK (fs != NULL);
		if (fs == NULL) {
			go_format_unref (fmt);
			gtk_widget_destroy (win);
			continue;
		}

		go_format_sel_set_style_format (GO_FORMAT_SEL (fs), fmt);
		CHECK (go_format_sel_get_fmt (GO_FORMAT_SEL (fs)) != NULL);
		go_format_sel_format_classification (fmt);
		go_format_sel_show_preview (GO_FORMAT_SEL (fs));
		go_format_sel_hide_preview (GO_FORMAT_SEL (fs));
		go_format_sel_set_focus (GO_FORMAT_SEL (fs));
		go_format_sel_set_locale (GO_FORMAT_SEL (fs), "C");
		go_format_sel_set_dateconv (GO_FORMAT_SEL (fs),
					    go_date_conv_from_str ("Apple:1904"));
		CHECK (go_format_sel_get_dateconv (GO_FORMAT_SEL (fs)) != NULL);
		go_format_sel_editable_enters (GO_FORMAT_SEL (fs),
					       GTK_WINDOW (win));

		realize_and_destroy (fs);
		gtk_widget_destroy (win);
		go_format_unref (fmt);
	}

	/* The full variant differs only in formatting of the preview.  */
	{
		GtkWidget *fs = go_format_sel_new_full (TRUE);
		CHECK (fs != NULL);
		if (fs != NULL)
			realize_and_destroy (fs);
	}
}

static void
test_font_sel (void)
{
	GtkWidget *fs = go_font_sel_new ();
	GOFont const *font;

	CHECK (fs != NULL);
	if (fs == NULL)
		return;

	font = go_font_new_by_name ("Sans 12");
	if (font != NULL) {
		go_font_sel_set_font (GO_FONT_SEL (fs), font);
		go_font_unref (font);
	}
	/* go_font_sel_get_font is a known stub that always returns NULL.  */
	(void) go_font_sel_get_font (GO_FONT_SEL (fs));

	go_font_sel_set_sample_text (GO_FONT_SEL (fs), "Sample text");
	CHECK (go_font_sel_get_sample_attributes (GO_FONT_SEL (fs)) != NULL);

	go_font_sel_set_family (GO_FONT_SEL (fs), "Sans");
	go_font_sel_set_size (GO_FONT_SEL (fs), 14);
	go_font_sel_set_style (GO_FONT_SEL (fs), PANGO_WEIGHT_BOLD,
			       PANGO_STYLE_ITALIC);
	go_font_sel_set_strikethrough (GO_FONT_SEL (fs), TRUE);
	go_font_sel_set_color (GO_FONT_SEL (fs), GO_COLOR_RED, FALSE);
	go_font_sel_set_script (GO_FONT_SEL (fs), GO_FONT_SCRIPT_STANDARD);

	{
		PangoFontDescription *desc;

		desc = pango_font_description_from_string ("Sans 12");
		go_font_sel_set_font_desc (GO_FONT_SEL (fs), desc);
		pango_font_description_free (desc);

		desc = go_font_sel_get_font_desc (GO_FONT_SEL (fs));
		if (desc != NULL)
			pango_font_description_free (desc);
	}

	{
		GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);

		go_font_sel_editable_enters (GO_FONT_SEL (fs), GTK_WINDOW (win));
		realize_and_destroy (fs);
		gtk_widget_destroy (win);
	}

	/* Color needs to be enabled at construction time.  */
	{
		GtkWidget *fs2 = g_object_new (go_font_sel_get_type (),
					       "show-color", TRUE,
					       "show-style", TRUE,
					       "show-script", TRUE,
					       "show-strikethrough", TRUE,
					       "show-underline", TRUE,
					       NULL);

		CHECK (fs2 != NULL);
		if (fs2 != NULL) {
			go_font_sel_set_color (GO_FONT_SEL (fs2),
					       GO_COLOR_RED, FALSE);
			CHECK (go_font_sel_get_color (GO_FONT_SEL (fs2)) ==
			       GO_COLOR_RED);
			realize_and_destroy (fs2);
		}
	}
}

static void
test_font_sel_dialog (void)
{
	GtkWidget *dlg = go_font_sel_dialog_new ();

	CHECK (dlg != NULL);
	if (dlg != NULL)
		show_and_destroy (dlg);
}

/* ------------------------------------------------------------------------- */
/* Combo box                                                                 */
/* ------------------------------------------------------------------------- */

static void
test_combo_box (void)
{
	GOComboBox *combo = g_object_new (go_combo_box_get_type (), NULL);
	GtkWidget *display = gtk_label_new ("display");
	GtkWidget *popdown = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
	GtkWidget *focus = gtk_entry_new ();
	int x = 0, y = 0;

	CHECK (GO_IS_COMBO_BOX (combo));
	if (!GO_IS_COMBO_BOX (combo)) {
		g_object_unref (combo);
		return;
	}

	go_combo_box_construct (combo, display, popdown, focus);
	go_combo_box_set_title (combo, "Test");
	CHECK (g_strcmp0 (go_combo_box_get_title (combo), "Test") == 0);
	go_combo_box_set_tooltip (combo, NULL, "text", "private text");
	go_combo_box_set_relief (combo, GTK_RELIEF_NONE);
	go_combo_box_set_tearable (combo, TRUE);
	CHECK (!_go_combo_is_updating (combo));

	/* Position needs realized windows to work with.  */
	{
		GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);

		gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
		gtk_container_add (GTK_CONTAINER (win), GTK_WIDGET (combo));
		gtk_widget_show_all (win);
		pump_events ();
		go_combo_box_get_pos (combo, &x, &y);
		gtk_widget_destroy (win);
		pump_events ();
	}
}

/* ------------------------------------------------------------------------- */
/* Style editor                                                              */
/* ------------------------------------------------------------------------- */

/* Minimal standalone object with the "style" property, "document" property
 * and "style-changed" signal that the style editor expects.  */
typedef struct {
	GObject parent;
	GOStyle *style;
	GODoc *doc;
} TestStyled;

typedef struct {
	GObjectClass parent;
} TestStyledClass;

enum {
	TEST_STYLED_PROP_0,
	TEST_STYLED_PROP_STYLE,
	TEST_STYLED_PROP_DOCUMENT
};

enum {
	TEST_STYLED_STYLE_CHANGED,
	TEST_STYLED_LAST_SIGNAL
};

static guint test_styled_signals[TEST_STYLED_LAST_SIGNAL];

GType test_styled_get_type (void);
#define TEST_TYPE_STYLED (test_styled_get_type ())
#define TEST_STYLED(o) (G_TYPE_CHECK_INSTANCE_CAST ((o), TEST_TYPE_STYLED, TestStyled))

G_DEFINE_TYPE (TestStyled, test_styled, G_TYPE_OBJECT)

static void
test_styled_set_property (GObject *obj, guint id, GValue const *value,
			  GParamSpec *pspec)
{
	TestStyled *ts = TEST_STYLED (obj);

	switch (id) {
	case TEST_STYLED_PROP_STYLE:
		ts->style = g_value_get_pointer (value);
		break;
	case TEST_STYLED_PROP_DOCUMENT:
		ts->doc = g_value_get_object (value);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, id, pspec);
		break;
	}
}

static void
test_styled_get_property (GObject *obj, guint id, GValue *value,
			  GParamSpec *pspec)
{
	TestStyled *ts = TEST_STYLED (obj);

	switch (id) {
	case TEST_STYLED_PROP_STYLE:
		g_value_set_pointer (value, ts->style);
		break;
	case TEST_STYLED_PROP_DOCUMENT:
		g_value_set_object (value, ts->doc);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, id, pspec);
		break;
	}
}

static void
test_styled_class_init (TestStyledClass *klass)
{
	GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

	gobject_class->set_property = test_styled_set_property;
	gobject_class->get_property = test_styled_get_property;

	g_object_class_install_property (gobject_class, TEST_STYLED_PROP_STYLE,
		g_param_spec_pointer ("style", "Style", "Current style",
			G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
	g_object_class_install_property (gobject_class, TEST_STYLED_PROP_DOCUMENT,
		g_param_spec_object ("document", "Document", "Document",
			GO_TYPE_DOC, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

	test_styled_signals[TEST_STYLED_STYLE_CHANGED] =
		g_signal_new ("style-changed", G_TYPE_FROM_CLASS (klass),
			G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL,
			G_TYPE_NONE, 0);
}

static void
test_styled_init (TestStyled *ts)
{
	ts->style = NULL;
	ts->doc = NULL;
}

static GOImage *
make_test_image (void)
{
	GdkPixbuf *pb = make_pixbuf (0xff0000ffu);
	gchar *buf = NULL;
	gsize len = 0;
	GOImage *image = NULL;

	if (gdk_pixbuf_save_to_buffer (pb, &buf, &len, "png", NULL, NULL))
		image = go_image_new_from_data ("png", (const guint8 *) buf,
						len, NULL, NULL);
	g_free (buf);
	g_object_unref (pb);
	return image;
}

static GtkWidget *
find_named_widget (GtkWidget *w, const char *name)
{
	if (g_strcmp0 (gtk_buildable_get_name (GTK_BUILDABLE (w)), name) == 0)
		return w;
	if (GTK_IS_CONTAINER (w)) {
		GList *l, *children = gtk_container_get_children (GTK_CONTAINER (w));

		for (l = children; l != NULL; l = l->next) {
			GtkWidget *found = find_named_widget (l->data, name);

			if (found != NULL) {
				g_list_free (children);
				return found;
			}
		}
		g_list_free (children);
	}
	return NULL;
}

static gboolean
answer_image_dialog (G_GNUC_UNUSED gpointer data)
{
	GList *l, *tops = gtk_window_list_toplevels ();

	for (l = tops; l != NULL; l = l->next)
		if (GTK_IS_DIALOG (l->data) && gtk_widget_get_visible (l->data))
			gtk_dialog_response (GTK_DIALOG (l->data),
					     GTK_RESPONSE_CANCEL);
	g_list_free (tops);
	return G_SOURCE_REMOVE;
}

static void
destroy_dialogs (void)
{
	GList *l, *tops = gtk_window_list_toplevels ();

	for (l = tops; l != NULL; l = l->next)
		if (GTK_IS_DIALOG (l->data))
			gtk_widget_destroy (GTK_WIDGET (l->data));
	g_list_free (tops);
}

/* Trigger every control in the style editor so the callback connected to
 * each one runs.  "fill-image-fit" and the image selector are handled
 * beforehand because their callbacks demand an image fill type.  */
static void
exercise_style_widgets (GtkWidget *w, gpointer data)
{
	GOStyle *style = data;
	const char *name = gtk_buildable_get_name (GTK_BUILDABLE (w));

	if (GO_IS_SELECTOR (w)) {
		go_selector_activate (GO_SELECTOR (w));
	} else if (GO_IS_ROTATION_SEL (w)) {
		int angle = go_rotation_sel_get_rotation (GO_ROTATION_SEL (w));

		go_rotation_sel_set_rotation (GO_ROTATION_SEL (w),
					      (angle + 45) % 360);
	} else if (GO_IS_FONT_SEL (w)) {
		PangoAttrList *attrs = pango_attr_list_new ();

		pango_attr_list_insert (attrs, pango_attr_family_new ("Sans"));
		g_signal_emit_by_name (w, "font_changed", attrs);
		pango_attr_list_unref (attrs);
	} else if (GTK_IS_SPIN_BUTTON (w)) {
		gtk_spin_button_set_value (GTK_SPIN_BUTTON (w),
			gtk_spin_button_get_value (GTK_SPIN_BUTTON (w)) + 1);
	} else if (GTK_IS_RANGE (w)) {
		/* The brightness callback requires a gradient fill.  */
		if (g_strcmp0 (name, "fill_brightness_scale") != 0 ||
		    (GO_IS_STYLE (style) &&
		     style->fill.type == GO_STYLE_FILL_GRADIENT))
			gtk_range_set_value (GTK_RANGE (w),
				gtk_range_get_value (GTK_RANGE (w)) + 0.25);
	} else if (GTK_IS_COMBO_BOX (w) && g_strcmp0 (name, "fill-image-fit") != 0) {
		GtkTreeModel *model = gtk_combo_box_get_model (GTK_COMBO_BOX (w));

		if (model != NULL) {
			int n = gtk_tree_model_iter_n_children (model, NULL);
			int active = gtk_combo_box_get_active (GTK_COMBO_BOX (w));

			if (n > 1)
				gtk_combo_box_set_active (GTK_COMBO_BOX (w),
							  (active + 1) % n);
		}
	}

	if (GTK_IS_CONTAINER (w))
		gtk_container_foreach (GTK_CONTAINER (w),
				       (GtkCallback) exercise_style_widgets, data);
}

static void
test_style_editor (void)
{
	TestStyled *obj = g_object_new (TEST_TYPE_STYLED, NULL);
	GODoc *doc = g_object_new (GO_TYPE_DOC, NULL);
	GOStyle *style = go_style_new ();
	GOStyle *def = go_style_new ();
	GOImage *image = make_test_image ();
	GtkWidget *notebook, *win, *button, *fit;

	CHECK (obj != NULL && doc != NULL && style != NULL && def != NULL);
	style->interesting_fields |= GO_STYLE_TEXT_LAYOUT;
	g_object_set (obj, "document", doc, NULL);
	g_object_set (obj, "style", style, NULL);
	if (image != NULL)
		go_doc_add_image (doc, "style-image", image);

	/* Run 1: image fill with a real image, and every control touched.  */
	style->fill.type = GO_STYLE_FILL_IMAGE;
	style->fill.image.image = image;
	notebook = go_style_get_editor (style, def, NULL, G_OBJECT (obj));
	CHECK (GTK_IS_NOTEBOOK (notebook));
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	gtk_window_set_default_size (GTK_WINDOW (win), 400, 600);
	gtk_container_add (GTK_CONTAINER (win), notebook);
	gtk_widget_show_all (win);
	pump_events ();

	/* The image fit combo and the image selector need the image fill
	 * type, which the generic walk below may change away from.  */
	fit = find_named_widget (notebook, "fill-image-fit");
	if (fit != NULL)
		gtk_combo_box_set_active (GTK_COMBO_BOX (fit),
			gtk_combo_box_get_active (GTK_COMBO_BOX (fit)) == 0 ? 1 : 0);
	button = find_named_widget (notebook, "fill_image_select_picture");
	CHECK (button != NULL);
	if (button != NULL) {
		g_timeout_add (50, answer_image_dialog, NULL);
		gtk_button_clicked (GTK_BUTTON (button));
		destroy_dialogs ();
	}

	/* The brightness callback needs a gradient fill type.  */
	style->fill.type = GO_STYLE_FILL_GRADIENT;
	{
		GtkWidget *brightness = find_named_widget (notebook,
							   "fill_brightness_scale");

		if (brightness != NULL)
			gtk_range_set_value (GTK_RANGE (brightness),
				gtk_range_get_value (GTK_RANGE (brightness)) + 0.25);
	}

	exercise_style_widgets (notebook, style);
	CHECK (obj->style == style);

	/* An external style change must update the editor controls.  */
	g_signal_emit (obj, test_styled_signals[TEST_STYLED_STYLE_CHANGED], 0);

	gtk_widget_destroy (win);
	pump_events ();
	destroy_dialogs ();

	/* Run 2: image fill without an image; exercises the "No image!"
	 * preview path.  */
	style->fill.type = GO_STYLE_FILL_IMAGE;
	style->fill.image.image = NULL;
	notebook = go_style_get_editor (style, def, NULL, G_OBJECT (obj));
	CHECK (GTK_IS_NOTEBOOK (notebook));
	exercise_style_widgets (notebook, style);
	g_object_ref_sink (notebook);
	gtk_widget_destroy (notebook);
	g_object_unref (notebook);

	/* Run 3: watch for external changes and notify one.  */
	{
		GOEditor *editor = go_editor_new ();

		go_style_populate_editor (style, editor, def, NULL,
					  G_OBJECT (obj), TRUE);
		notebook = go_editor_get_notebook (editor);
		go_editor_free (editor);
		CHECK (GTK_IS_NOTEBOOK (notebook));
		g_signal_emit (obj, test_styled_signals[TEST_STYLED_STYLE_CHANGED], 0);
		g_object_ref_sink (notebook);
		gtk_widget_destroy (notebook);
		g_object_unref (notebook);
	}

	g_object_unref (obj);
	g_object_unref (doc);
	g_object_unref (style);
	g_object_unref (def);
	if (image != NULL)
		g_object_unref (image);
}

/* ------------------------------------------------------------------------- */
/* GOEditor                                                                  */
/* ------------------------------------------------------------------------- */

static void
test_editor (void)
{
	GOEditor *editor = go_editor_new ();
	GOEditor *copy;
	GtkWidget *l1, *l2, *notebook, *page;
	unsigned stored = 0;

	CHECK (editor != NULL);
	CHECK (go_editor_get_type () != 0);

	copy = g_boxed_copy (go_editor_get_type (), editor);
	CHECK (copy == editor);

	l1 = gtk_label_new ("one");
	gtk_buildable_set_name (GTK_BUILDABLE (l1), "editor-page-one");
	l2 = gtk_label_new ("two");
	go_editor_add_page (editor, l1, "One");
	go_editor_set_use_scrolled_window (editor, TRUE);
	go_editor_add_page (editor, l2, "Two");

	go_editor_register_widget (editor, l1);
	CHECK (go_editor_get_registered_widget (editor, "editor-page-one") == l1);
	CHECK (go_editor_get_registered_widget (editor, "no-such-widget") == NULL);
	page = go_editor_get_page (editor, "One");
	CHECK (page != NULL);
	CHECK (go_editor_get_page (editor, "no-such-page") == NULL);

	go_editor_set_store_page (editor, &stored);
	notebook = go_editor_get_notebook (editor);
	CHECK (GTK_IS_NOTEBOOK (notebook));
	CHECK (gtk_notebook_get_n_pages (GTK_NOTEBOOK (notebook)) == 2);
	gtk_notebook_set_current_page (GTK_NOTEBOOK (notebook), 0);
	gtk_notebook_set_current_page (GTK_NOTEBOOK (notebook), 1);
	CHECK (stored == 1);

	g_object_ref_sink (notebook);
	gtk_widget_destroy (notebook);
	g_object_unref (notebook);

	go_editor_free (copy);
	go_editor_free (editor);
}

/* ------------------------------------------------------------------------- */
/* Actions                                                                   */
/* ------------------------------------------------------------------------- */

static void
proxy_action (GtkAction *action)
{
	G_GNUC_BEGIN_IGNORE_DEPRECATIONS
	{
		const char *name = gtk_action_get_name (action);

		CHECK (name != NULL);
		if (name != NULL) {
			GtkActionGroup *group;
			GtkUIManager *ui;
			char *xml;

			group = gtk_action_group_new ("test-gtk-actions");
			ui = gtk_ui_manager_new ();
			xml = g_strdup_printf
				("<ui><toolbar><toolitem action='%s'/></toolbar>"
				 "<popup><menuitem action='%s'/></popup></ui>",
				 name, name);

			gtk_action_group_add_action (group, action);
			gtk_ui_manager_insert_action_group (ui, group, 0);
			gtk_ui_manager_add_ui_from_string (ui, xml, -1, NULL);
			gtk_ui_manager_ensure_update (ui);

			CHECK (gtk_ui_manager_get_widget (ui, "/ui/toolbar") != NULL);

			g_free (xml);
			g_object_unref (ui);
			g_object_unref (group);
		}
	}
	G_GNUC_END_IGNORE_DEPRECATIONS
}

static void
test_action_combo_color (void)
{
	GOActionComboColor *a;
	gboolean is_default = FALSE;

	a = go_action_combo_color_new ("TestGtkColorAction", NULL,
				       "Automatic", GO_COLOR_BLUE, NULL);
	CHECK (a != NULL);
	if (a == NULL)
		return;

	go_action_combo_color_set_group (a, NULL);
	CHECK (go_action_combo_color_get_color (a, &is_default) == GO_COLOR_BLUE);
	CHECK (is_default);
	go_action_combo_color_set_color (a, GO_COLOR_RED);
	CHECK (go_action_combo_color_get_color (a, NULL) == GO_COLOR_RED);
	go_action_combo_color_set_allow_alpha (a, TRUE);

	proxy_action (GTK_ACTION (a));
	g_object_unref (a);
}

static void
test_action_combo_pixmaps (void)
{
	static const GOActionComboPixmapsElement elements[] = {
		{ "one", "gtk-ok", 1 },
		{ "two", "gtk-cancel", 2 },
		{ NULL, NULL, 0 }
	};
	GOActionComboPixmaps *a;
	int index = -1;

	a = go_action_combo_pixmaps_new ("TestGtkPixmapsAction", elements, 2, 1);
	CHECK (a != NULL);
	if (a == NULL)
		return;

	CHECK (go_action_combo_pixmaps_get_selected (a, &index) == 1);
	CHECK (go_action_combo_pixmaps_select_id (a, 2));
	CHECK (go_action_combo_pixmaps_get_selected (a, NULL) == 2);

	proxy_action (GTK_ACTION (a));
	g_object_unref (a);
}

static void
test_action_combo_text (void)
{
	GOActionComboText *a = g_object_new (go_action_combo_text_get_type (),
					     "name", "TestGtkTextAction",
					     "label", "Text", NULL);
	CHECK (a != NULL);
	if (a == NULL)
		return;

	go_action_combo_text_add_item (a, "Item One");
	go_action_combo_text_add_item (a, "Item Two");
	go_action_combo_text_set_width (a, "Widest item");
	go_action_combo_text_set_entry (a, "Item One",
					GO_ACTION_COMBO_SEARCH_FROM_TOP);
	CHECK (go_action_combo_text_get_entry (a) != NULL);

	proxy_action (GTK_ACTION (a));
	g_object_unref (a);
}

static void
test_action_combo_stack (void)
{
	GOActionComboStack *a = g_object_new (go_action_combo_stack_get_type (),
					      "name", "TestGtkStackAction",
					      "label", "Stack", NULL);
	int key1 = 1, key2 = 2;

	CHECK (a != NULL);
	if (a == NULL)
		return;

	go_action_combo_stack_push (a, "First", &key1);
	go_action_combo_stack_push (a, "Second", &key2);
	CHECK (go_action_combo_stack_selection (a) == &key2);
	go_action_combo_stack_truncate (a, 1);
	CHECK (go_action_combo_stack_selection (a) == &key2);
	go_action_combo_stack_pop (a, 1);
	CHECK (go_action_combo_stack_selection (a) == NULL);

	proxy_action (GTK_ACTION (a));
	g_object_unref (a);
}

/* ------------------------------------------------------------------------- */
/* Graph widget                                                              */
/* ------------------------------------------------------------------------- */

static void
test_graph_widget (void)
{
	GtkWidget *gw = go_graph_widget_new (NULL);
	GogGraph *graph;

	CHECK (gw != NULL);
	if (gw == NULL)
		return;

	graph = go_graph_widget_get_graph (GO_GRAPH_WIDGET (gw));
	CHECK (graph != NULL);
	CHECK (go_graph_widget_get_chart (GO_GRAPH_WIDGET (gw)) != NULL);
	CHECK (go_graph_widget_get_renderer (GO_GRAPH_WIDGET (gw)) != NULL);

	go_graph_widget_set_size_mode (GO_GRAPH_WIDGET (gw),
				       GO_GRAPH_WIDGET_SIZE_MODE_FIXED_SIZE,
				       320, 200);
	realize_and_destroy (gw);

	/* Same again with an explicit graph.  */
	graph = g_object_new (GOG_TYPE_GRAPH, NULL);
	gw = go_graph_widget_new (graph);
	CHECK (gw != NULL);
	CHECK (go_graph_widget_get_graph (GO_GRAPH_WIDGET (gw)) == graph);
	go_graph_widget_set_size_mode (GO_GRAPH_WIDGET (gw),
				       GO_GRAPH_WIDGET_SIZE_MODE_FIXED_SIZE,
				       100, 100);
	realize_and_destroy (gw);
	g_object_unref (graph);
}

#endif /* GOFFICE_WITH_GTK */

/* ------------------------------------------------------------------------- */

int
main (G_GNUC_UNUSED int argc, G_GNUC_UNUSED char **argv)
{
	GString *passes;

#ifdef GOFFICE_WITH_GTK
	/* Everything below needs a display connection; without one the
	 * widgets cannot be instantiated at all.  */
	have_display = gtk_init_check (NULL, NULL);
#endif

	libgoffice_init ();

#ifdef GOFFICE_WITH_GTK
	passes = g_string_new ("color group");
	test_color_group ();

	g_string_append (passes, ", url helpers");
	test_url_helpers ();

	if (have_display) {
		g_string_append (passes, ", helpers");
		test_helpers ();

		g_string_append (passes, ", builder");
		test_builder ();

		g_string_append (passes, ", selectors");
		test_selectors ();

		g_string_append (passes, ", palette");
		test_palette ();

		g_string_append (passes, ", color palette");
		test_color_palette ();

		g_string_append (passes, ", combo color");
		test_combo_color ();

		g_string_append (passes, ", combo pixmaps");
		test_combo_pixmaps ();

		g_string_append (passes, ", menu pixmaps");
		test_menu_pixmaps ();

		g_string_append (passes, ", option menu");
		test_option_menu ();

		g_string_append (passes, ", calendar button");
		test_calendar_button ();

		g_string_append (passes, ", arrow selector");
		test_arrow_sel ();

		g_string_append (passes, ", rotation selector");
		test_rotation_sel ();

		g_string_append (passes, ", 3d rotation selector");
		test_3d_rotation_sel ();

		g_string_append (passes, ", charmap selector");
		test_charmap_sel ();

		g_string_append (passes, ", locale selector");
		test_locale_sel ();

		g_string_append (passes, ", math editor");
		test_math_editor ();

		g_string_append (passes, ", format selector");
		test_format_sel ();

		g_string_append (passes, ", font selector");
		test_font_sel ();

		g_string_append (passes, ", font selector dialog");
		test_font_sel_dialog ();

		g_string_append (passes, ", combo box");
		test_combo_box ();

		g_string_append (passes, ", style editor");
		test_style_editor ();

		g_string_append (passes, ", editor");
		test_editor ();

		g_string_append (passes, ", action combo color");
		test_action_combo_color ();

		g_string_append (passes, ", action combo pixmaps");
		test_action_combo_pixmaps ();

		g_string_append (passes, ", action combo text");
		test_action_combo_text ();

		g_string_append (passes, ", action combo stack");
		test_action_combo_stack ();

		g_string_append (passes, ", graph widget");
		test_graph_widget ();
	} else
		skip ("gtk display tests (no display connection)");
#else
	passes = g_string_new ("");
	skip ("gtk tests (no Gtk support)");
#endif

	g_print ("test-gtk: exercised %s\n", passes->str);
	g_string_free (passes, TRUE);

	libgoffice_shutdown ();

	if (skips)
		g_print ("test-gtk: %d group(s) skipped.\n", skips);
	if (failures)
		g_printerr ("%d test-gtk test(s) failed.\n", failures);

	return failures ? 1 : 0;
}
