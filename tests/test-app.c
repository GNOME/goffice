/*
 * test-app.c:  Tests for the goffice application support library.
 *
 * This covers the document, command/IO context, configuration,
 * file-opener/saver registry and the plugin machinery.  The whole
 * module is display independent, so no wrapper script is needed.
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
#include <goffice/goffice-priv.h>
#include <goffice/app/error-info.h>
#include <goffice/app/go-cmd-context.h>
#include <goffice/app/go-cmd-context-impl.h>
#include <goffice/app/io-context.h>
#include <goffice/app/go-conf.h>
#include <goffice/app/go-doc.h>
#include <goffice/app/go-doc-impl.h>
#include <goffice/app/go-doc-control.h>
#include <goffice/app/go-doc-control-impl.h>
#include <goffice/app/go-view.h>
#include <goffice/app/file.h>
#include <goffice/app/go-plugin.h>
#include <goffice/app/go-plugin-service.h>
#include <goffice/app/go-plugin-loader.h>
#include <goffice/app/go-plugin-loader-module.h>

#include <errno.h>
#include <stdarg.h>
#include <string.h>

static int failures;
static int skips;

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
	g_print ("test-app: skipped %s\n", what);
}

/* ------------------------------------------------------------------------- */
/* Error info                                                                */
/* ------------------------------------------------------------------------- */

static GOErrorInfo *
error_info_warning (char const *fmt, ...)
{
	va_list args;
	GOErrorInfo *res;

	va_start (args, fmt);
	res = go_error_info_new_vprintf (GO_WARNING, fmt, args);
	va_end (args);
	return res;
}

static void
test_error_info (void)
{
	GOErrorInfo *info, *detail, *copy;
	GSList *details;

	info = go_error_info_new_printf ("message %d", 1);
	CHECK (info != NULL);
	CHECK (go_error_info_peek_message (info) != NULL);
	CHECK (g_strcmp0 (go_error_info_peek_message (info), "message 1") == 0);
	CHECK (go_error_info_peek_severity (info) == GO_ERROR);
	CHECK (go_error_info_peek_details (info) == NULL);

	detail = go_error_info_new_str ("detail");
	CHECK (go_error_info_peek_message (detail) != NULL);
	go_error_info_add_details (info, detail);
	details = go_error_info_peek_details (info);
	CHECK (details != NULL && details->data != NULL);
	CHECK (go_error_info_peek_details (info)->next == NULL);

	/* The boxed copy function refs the error info.  */
	copy = g_boxed_copy (go_error_info_get_type (), info);
	CHECK (copy == info);
	g_boxed_free (go_error_info_get_type (), copy);

	go_error_info_print (info);
	go_error_info_free (info);

	/* Shared details get deep copied.  */
	detail = go_error_info_new_str ("shared");
	{
		GOErrorInfo *shared = g_boxed_copy (go_error_info_get_type (), detail);

		info = go_error_info_new_str ("parent");
		go_error_info_add_details (info, shared);
		CHECK (go_error_info_peek_details (info) != NULL);
		CHECK (go_error_info_peek_details (info)->data != detail);
		go_error_info_free (info);
	}
	go_error_info_free (detail);

	/* Message-less details are spliced in.  */
	detail = go_error_info_new_str (NULL);
	go_error_info_add_details (detail, go_error_info_new_str ("inner"));
	info = go_error_info_new_str ("outer");
	go_error_info_add_details (info, detail);
	CHECK (go_error_info_peek_details (info) != NULL);
	CHECK (go_error_info_peek_details (info)->next == NULL);
	go_error_info_free (info);

	/* Detail lists.  */
	details = NULL;
	details = g_slist_append (details, go_error_info_new_str ("a"));
	details = g_slist_append (details, go_error_info_new_str ("b"));
	info = go_error_info_new_str_with_details_list ("list", details);
	CHECK (g_slist_length (go_error_info_peek_details (info)) == 2);
	go_error_info_free (info);

	details = NULL;
	details = g_slist_append (details, go_error_info_new_str ("x"));
	info = go_error_info_new_str ("base");
	go_error_info_add_details_list (info, details);
	CHECK (g_slist_length (go_error_info_peek_details (info)) == 1);
	go_error_info_free (info);

	/* One detail via the helper.  */
	detail = go_error_info_new_str ("only");
	info = go_error_info_new_str_with_details ("with one", detail);
	CHECK (g_slist_length (go_error_info_peek_details (info)) == 1);
	go_error_info_free (info);

	/* From an error info list.  */
	{
		GSList *errors = NULL;

		info = go_error_info_new_from_error_list (NULL);
		CHECK (info == NULL);

		errors = g_slist_append (errors, go_error_info_new_str ("single"));
		info = go_error_info_new_from_error_list (errors);
		CHECK (info != NULL);
		CHECK (g_strcmp0 (go_error_info_peek_message (info), "single") == 0);
		go_error_info_free (info);

		errors = NULL;
		errors = g_slist_append (errors, go_error_info_new_str ("one"));
		errors = g_slist_append (errors, go_error_info_new_str ("two"));
		info = go_error_info_new_from_error_list (errors);
		CHECK (info != NULL);
		CHECK (g_slist_length (go_error_info_peek_details (info)) == 2);
		go_error_info_free (info);
	}

	/* From errno.  */
	errno = ENOENT;
	info = go_error_info_new_from_errno ();
	CHECK (info != NULL);
	CHECK (go_error_info_peek_message (info) != NULL);
	go_error_info_free (info);

	/* Warning severity.  */
	{
		GOErrorInfo *w = error_info_warning ("warn %s", "ed");

		CHECK (w != NULL);
		CHECK (go_error_info_peek_severity (w) == GO_WARNING);
		go_error_info_print (w);
		go_error_info_free (w);
	}

	/* The details list is walked when printing.  */
	info = go_error_info_new_str ("outer");
	details = NULL;
	details = g_slist_append (details, go_error_info_new_str ("d1"));
	details = g_slist_append (details, go_error_info_new_str ("d2"));
	go_error_info_add_details_list (info, details);
	CHECK (g_slist_length (go_error_info_peek_details (info)) == 2);
	go_error_info_print (info);
	go_error_info_free (info);
}

/* ------------------------------------------------------------------------- */
/* Command and IO contexts                                                   */
/* ------------------------------------------------------------------------- */

typedef struct {
	GObject base;
	int errors;
	int error_infos;
	int error_info_lists;
	int progress_sets;
	int progress_messages;
	int password_gets;
	int sensitive_sets;
} TestCmdContext;

typedef struct {
	GObjectClass base;
} TestCmdContextClass;

GType test_cmd_context_get_type (void);
#define TEST_TYPE_CMD_CONTEXT (test_cmd_context_get_type ())
#define TEST_CMD_CONTEXT(o) (G_TYPE_CHECK_INSTANCE_CAST ((o), TEST_TYPE_CMD_CONTEXT, TestCmdContext))
#define TEST_IS_CMD_CONTEXT(o) (G_TYPE_CHECK_INSTANCE_TYPE ((o), TEST_TYPE_CMD_CONTEXT))

static void test_cmd_context_init_iface (GOCmdContextClass *iface);

static void
test_cmd_context_error (GOCmdContext *cc, G_GNUC_UNUSED GError *err)
{
	TEST_CMD_CONTEXT (cc)->errors++;
}

static void
test_cmd_context_error_info (GOCmdContext *cc, G_GNUC_UNUSED GOErrorInfo *err)
{
	TEST_CMD_CONTEXT (cc)->error_infos++;
}

static void
test_cmd_context_error_info_list (GOCmdContext *cc, G_GNUC_UNUSED GSList *errs)
{
	TEST_CMD_CONTEXT (cc)->error_info_lists++;
}

static char *
test_cmd_context_get_password (GOCmdContext *cc, G_GNUC_UNUSED char const *filename)
{
	TEST_CMD_CONTEXT (cc)->password_gets++;
	return g_strdup ("secret");
}

static void
test_cmd_context_set_sensitive (GOCmdContext *cc, G_GNUC_UNUSED gboolean sensitive)
{
	TEST_CMD_CONTEXT (cc)->sensitive_sets++;
}

static void
test_cmd_context_progress_set (GOCmdContext *cc, G_GNUC_UNUSED double f)
{
	TEST_CMD_CONTEXT (cc)->progress_sets++;
}

static void
test_cmd_context_progress_message_set (GOCmdContext *cc, G_GNUC_UNUSED char const *msg)
{
	TEST_CMD_CONTEXT (cc)->progress_messages++;
}

G_DEFINE_TYPE_WITH_CODE (TestCmdContext, test_cmd_context, G_TYPE_OBJECT,
	G_IMPLEMENT_INTERFACE (GO_TYPE_CMD_CONTEXT, test_cmd_context_init_iface))

static void
test_cmd_context_class_init (G_GNUC_UNUSED TestCmdContextClass *klass)
{
}

static void
test_cmd_context_init (G_GNUC_UNUSED TestCmdContext *cc)
{
}

static void
test_cmd_context_init_iface (GOCmdContextClass *iface)
{
	iface->error.error = test_cmd_context_error;
	iface->error.error_info = test_cmd_context_error_info;
	iface->error.error_info_list = test_cmd_context_error_info_list;
	iface->get_password = test_cmd_context_get_password;
	iface->set_sensitive = test_cmd_context_set_sensitive;
	iface->progress_set = test_cmd_context_progress_set;
	iface->progress_message_set = test_cmd_context_progress_message_set;
}

static void
test_cmd_context (void)
{
	TestCmdContext *cc = g_object_new (test_cmd_context_get_type (), NULL);
	GOErrorInfo *info;
	GSList *list;
	char *password;

	CHECK (GO_IS_CMD_CONTEXT (cc));

	go_cmd_context_error_system (GO_CMD_CONTEXT (cc), "system failure");
	CHECK (cc->errors == 1);
	go_cmd_context_error_system (GO_CMD_CONTEXT (cc), NULL);
	CHECK (cc->errors == 2);
	go_cmd_context_error_import (GO_CMD_CONTEXT (cc), "import failure");
	go_cmd_context_error_export (GO_CMD_CONTEXT (cc), "export failure");
	go_cmd_context_error_invalid (GO_CMD_CONTEXT (cc), "value", "42");
	CHECK (cc->errors == 5);

	info = go_error_info_new_str ("info");
	go_cmd_context_error_info (GO_CMD_CONTEXT (cc), info);
	CHECK (cc->error_infos == 1);
	go_error_info_free (info);

	list = g_slist_append (NULL, go_error_info_new_str ("e"));
	go_cmd_context_error_info_list (GO_CMD_CONTEXT (cc), list);
	CHECK (cc->error_info_lists == 1);
	g_slist_free_full (list, (GDestroyNotify) go_error_info_free);

	password = go_cmd_context_get_password (GO_CMD_CONTEXT (cc), "file");
	CHECK (g_strcmp0 (password, "secret") == 0);
	g_free (password);
	CHECK (cc->password_gets == 1);

	go_cmd_context_set_sensitive (GO_CMD_CONTEXT (cc), FALSE);
	CHECK (cc->sensitive_sets == 1);

	{
		GError *gerr = g_error_new_literal (go_error_system (), 0, "direct");
		go_cmd_context_error (GO_CMD_CONTEXT (cc), gerr);
		g_error_free (gerr);
		CHECK (cc->errors == 6);
	}

	g_object_unref (cc);
}

static void
test_io_context (void)
{
	TestCmdContext *cc = g_object_new (test_cmd_context_get_type (), NULL);
	GOIOContext *ioc = go_io_context_new (GO_CMD_CONTEXT (cc));
	GOErrorInfo *info;

	CHECK (ioc != NULL);
	if (ioc == NULL) {
		g_object_unref (cc);
		return;
	}

	CHECK (!go_io_error_occurred (ioc));
	CHECK (!go_io_warning_occurred (ioc));

	go_io_error_string (ioc, "something is wrong");
	CHECK (go_io_error_occurred (ioc));

	info = go_error_info_new_str ("pushed");
	go_io_error_push (ioc, info);
	info = go_error_info_new_str ("set");
	go_io_error_info_set (ioc, info);
	go_io_error_unknown (ioc);

	go_io_error_display (ioc);
	CHECK (cc->error_infos + cc->error_info_lists >= 1);
	CHECK (go_io_error_occurred (ioc));

	go_io_error_clear (ioc);
	CHECK (!go_io_error_occurred (ioc));

	/* Warnings.  */
	go_io_warning (ioc, "warning %d", 1);
	CHECK (go_io_warning_occurred (ioc));
	go_io_warning_unknown_font (ioc, "NoSuchFont");
	go_io_warning_unknown_function (ioc, "NOSUCHFUNCTION");
	go_io_warning_unsupported_feature (ioc, "colours");

	/* Progress.  */
	go_io_progress_message (ioc, "working");
	go_io_progress_update (ioc, 0.5);
	go_io_progress_range_push (ioc, 0.0, 1.0);
	go_io_progress_range_pop (ioc);
	go_io_count_progress_set (ioc, 10, 1);
	go_io_count_progress_update (ioc, 3);
	go_io_value_progress_set (ioc, 100, 1);
	go_io_value_progress_update (ioc, 42);
	go_io_progress_unset (ioc);

	go_io_context_set_num_files (ioc, 2);
	go_io_context_processing_file (ioc, "file:///tmp/x.tst");

	{
		char *password = go_cmd_context_get_password (GO_CMD_CONTEXT (ioc),
							      "file");

		CHECK (g_strcmp0 (password, "secret") == 0);
		g_free (password);
	}

	go_cmd_context_set_sensitive (GO_CMD_CONTEXT (ioc), FALSE);

	g_object_unref (ioc);
	g_object_unref (cc);
}

/* ------------------------------------------------------------------------- */
/* Configuration                                                             */
/* ------------------------------------------------------------------------- */

static void
test_conf (void)
{
	GOConfNode *node;

	/* Without an installed schema the node cannot be created, but the
	 * lookups and fallbacks must run.  */
	node = go_conf_get_node (NULL, "test-app");
	if (node == NULL) {
		skip ("configuration tests (no installed schema)");
	} else {
		CHECK (go_conf_get_node (node, "leaf") != NULL);
		go_conf_free_node (node);
	}

	go_conf_free_node (NULL);

	/* All the query functions must tolerate a missing node.  */
	CHECK (go_conf_get_bool (node, "bool") == FALSE);
	CHECK (go_conf_get_int (node, "int") == 0);
	CHECK (go_conf_get_double (node, "double") == 0);
	CHECK (go_conf_get_string (node, "string") == NULL);
	CHECK (go_conf_get_str_list (node, "list") == NULL);
	CHECK (go_conf_load_bool (node, "bool", TRUE) == TRUE);
	CHECK (go_conf_load_int (node, "int", -5, 5, 3) == 3);
	CHECK (go_conf_load_double (node, "double", -5, 5, 2.5) == 2.5);
	CHECK (go_conf_load_string (node, "string") == NULL);
	CHECK (go_conf_load_str_list (node, "list") == NULL);
	CHECK (go_conf_load_enum (node, "enum", go_file_format_level_get_type (),
				  (int) GO_FILE_FL_AUTO) == (int) GO_FILE_FL_AUTO);
	CHECK (go_conf_get_enum_as_str (node, "enum") == NULL);

	/* Setters with a missing node are no-ops.  */
	go_conf_set_bool (node, "bool", TRUE);
	go_conf_set_int (node, "int", 42);
	go_conf_set_double (node, "double", 1.5);
	go_conf_set_string (node, "string", "value");
	go_conf_set_str_list (node, "list", NULL);
	go_conf_set_enum (node, "enum", go_file_format_level_get_type (),
			  GO_FILE_FL_AUTO);
	go_conf_sync (node);
}

/* ------------------------------------------------------------------------- */
/* Documents                                                                 */
/* ------------------------------------------------------------------------- */

static void
doc_start (GsfXMLIn *xin, xmlChar const **attrs)
{
	go_doc_read (GO_DOC (xin->user_state), xin, attrs);
}

static const GsfXMLInNode doc_nodes[] = {
	GSF_XML_IN_NODE (DOC, DOC, -1, "GODoc", FALSE, doc_start, NULL),
	GSF_XML_IN_NODE_END
};

static const char test_svg[] =
	"<?xml version='1.0'?><svg xmlns='http://www.w3.org/2000/svg'"
	" width='10' height='10'><rect width='10' height='10'"
	" fill='#ff0000'/></svg>";

static void
test_doc (void)
{
	GODoc *doc = g_object_new (GO_TYPE_DOC, NULL);
	GODoc *doc2;
	GDateTime *modtime;
	GsfDocMetaData *meta;
	GOImage *image, *got;
	GType svg_type;
	char *xml = NULL;
	gsize xml_len = 0;

	CHECK (GO_IS_DOC (doc));

	/* URI and state.  */
	CHECK (go_doc_set_uri (doc, "file:///tmp/test-app.goffice"));
	CHECK (g_strcmp0 (go_doc_get_uri (doc), "file:///tmp/test-app.goffice") == 0);
	CHECK (go_doc_set_uri (doc, NULL));
	CHECK (go_doc_get_uri (doc) == NULL);

	go_doc_set_dirty (doc, TRUE);
	CHECK (go_doc_is_dirty (doc));
	go_doc_set_dirty_time (doc, 1234567);
	CHECK (go_doc_get_dirty_time (doc) == 1234567);
	go_doc_set_pristine (doc, TRUE);
	CHECK (go_doc_is_pristine (doc));

	modtime = g_date_time_new_now_local ();
	go_doc_set_modtime (doc, modtime);
	CHECK (go_doc_get_modtime (doc) != NULL);
	CHECK (g_date_time_equal (go_doc_get_modtime (doc), modtime));
	go_doc_set_modtime (doc, NULL);
	CHECK (go_doc_get_modtime (doc) == NULL);
	g_date_time_unref (modtime);

	go_doc_set_saved_state (doc, 5);
	go_doc_set_state (doc, 7);
	CHECK (go_doc_get_state (doc) == 7);
	CHECK (go_doc_is_dirty (doc));
	go_doc_set_state (doc, 5);
	CHECK (!go_doc_is_dirty (doc));
	{
		guint64 before = go_doc_get_state (doc);

		go_doc_bump_state (doc);
		CHECK (go_doc_get_state (doc) != before);
	}
	CHECK (go_doc_is_dirty (doc));

	/* Meta data.  */
	meta = gsf_doc_meta_data_new ();
	go_doc_set_meta_data (doc, meta);
	CHECK (go_doc_get_meta_data (doc) == meta);
	go_doc_update_meta_data (doc);
	g_object_unref (meta);

	/* Images.  */
	svg_type = go_image_type_for_format ("svg");
	CHECK (svg_type != 0);
	if (svg_type != 0)
		image = go_image_new_from_data ("svg", (const guint8 *) test_svg,
						strlen (test_svg), NULL, NULL);
	else
		image = NULL;

	if (image != NULL) {
		got = go_doc_add_image (doc, "pic", image);
		CHECK (got != NULL);
		CHECK (go_doc_get_image (doc, "pic") == got);
		CHECK (go_doc_get_images (doc) != NULL);
		CHECK (go_doc_add_image (doc, "pic", image) == got);
		got = go_doc_add_image (doc, "pic2", image);
		CHECK (got != NULL);
	}

	/* Writing needs an image buffer.  */
	{
		GsfOutput *output = gsf_output_memory_new ();
		GsfXMLOut *xout = gsf_xml_out_new (output);

		go_doc_init_write (doc, xout);
		if (image != NULL) {
			go_doc_save_image (doc, "pic");
			go_doc_save_image (doc, "pic2");
		}
		go_doc_write (doc, xout);
		g_object_unref (xout);

		{
			const guint8 *data;

			xml_len = gsf_output_size (output);
			data = gsf_output_memory_get_bytes (GSF_OUTPUT_MEMORY (output));
			xml = g_memdup2 (data, xml_len);
		}
		g_object_unref (output);
	}

	/* Reading back.  The document parser expects to be called from
	 * a GsfXMLIn state, which we provide ourselves.  */
	doc2 = g_object_new (GO_TYPE_DOC, NULL);
	{
		GsfInput *input = gsf_input_memory_new ((const guint8 *) xml,
							xml_len, FALSE);
		GsfXMLInDoc *xmldoc;

		go_doc_init_read (doc2, input);
		if (image != NULL) {
			CHECK (go_doc_image_fetch (doc2, "pic", svg_type) != NULL);
			CHECK (go_doc_image_fetch (doc2, "pic2", svg_type) != NULL);
		}

		xmldoc = gsf_xml_in_doc_new (doc_nodes, NULL);
		gsf_xml_in_doc_parse (xmldoc, input, doc2);
		gsf_xml_in_doc_free (xmldoc);

		go_doc_end_read (doc2);
		g_object_unref (input);
	}
	CHECK (image == NULL || go_doc_get_image (doc2, "pic") != NULL);
	g_object_unref (doc2);

	g_free (xml);

	if (image != NULL)
		g_object_unref (image);

	g_object_unref (doc);
}

static void
test_doc_control (void)
{
	GODocControl *dc = g_object_new (GO_TYPE_DOC_CONTROL, NULL);
	GODoc *doc = g_object_new (GO_TYPE_DOC, NULL);

	CHECK (GO_IS_DOC_CONTROL (dc));
	CHECK (go_doc_control_get_doc (dc) == NULL);

	go_doc_control_set_doc (dc, doc);
	CHECK (go_doc_control_get_doc (dc) == doc);
	go_doc_control_set_doc (dc, NULL);
	CHECK (go_doc_control_get_doc (dc) == NULL);

	g_object_unref (doc);
	g_object_unref (dc);

	CHECK (go_view_get_type () != 0);
}

/* ------------------------------------------------------------------------- */
/* File openers and savers                                                   */
/* ------------------------------------------------------------------------- */

static int opener_opens;
static int opener_enc_opens;
static int saver_saves;

static gboolean
test_opener_probe (G_GNUC_UNUSED GOFileOpener const *fo,
		   G_GNUC_UNUSED GsfInput *input,
		   G_GNUC_UNUSED GOFileProbeLevel pl)
{
	return TRUE;
}

static void
test_opener_open (G_GNUC_UNUSED GOFileOpener const *fo,
		  G_GNUC_UNUSED GOIOContext *ioc,
		  G_GNUC_UNUSED GoView *view,
		  G_GNUC_UNUSED GsfInput *input)
{
	opener_opens++;
}

static void
test_opener_open_with_enc (G_GNUC_UNUSED GOFileOpener const *fo,
			   G_GNUC_UNUSED gchar const *enc,
			   G_GNUC_UNUSED GOIOContext *ioc,
			   G_GNUC_UNUSED GoView *view,
			   G_GNUC_UNUSED GsfInput *input)
{
	opener_enc_opens++;
}

static void
test_saver_save (G_GNUC_UNUSED GOFileSaver const *fs,
		 G_GNUC_UNUSED GOIOContext *ioc,
		 G_GNUC_UNUSED GoView const *view,
		 G_GNUC_UNUSED GsfOutput *output)
{
	saver_saves++;
}

static void
test_file_registry (void)
{
	TestCmdContext *cc = g_object_new (test_cmd_context_get_type (), NULL);
	GOIOContext *ioc = go_io_context_new (GO_CMD_CONTEXT (cc));
	GOFileOpener *fo, *fo2;
	GOFileSaver *fs, *fs2;
	GSList *suffixes, *mimes;
	GList *list;
	GsfInput *input;

	CHECK (ioc != NULL);

	/* Openers.  */
	suffixes = g_slist_append (NULL, g_strdup ("tst"));
	mimes = g_slist_append (NULL, g_strdup ("application/x-goffice-test"));
	fo = go_file_opener_new ("test-app-opener", "Test opener",
				 suffixes, mimes,
				 test_opener_probe, test_opener_open);
	CHECK (fo != NULL);
	CHECK (g_strcmp0 (go_file_opener_get_id (fo), "test-app-opener") == 0);
	CHECK (g_strcmp0 (go_file_opener_get_description (fo), "Test opener") == 0);
	CHECK (go_file_opener_get_suffixes (fo) != NULL);
	CHECK (go_file_opener_get_mimes (fo) != NULL);
	CHECK (!go_file_opener_is_encoding_dependent (fo));
	go_file_opener_can_probe (fo, GO_FILE_PROBE_FILE_NAME);
	CHECK (go_file_opener_can_probe (fo, GO_FILE_PROBE_CONTENT));

	input = gsf_input_memory_new ((const guint8 *) "x", 1, FALSE);
	CHECK (go_file_opener_probe (fo, input, GO_FILE_PROBE_FILE_NAME));
	go_file_opener_open (fo, NULL, ioc, NULL, input);
	CHECK (opener_opens == 1);
	g_object_unref (input);

	go_file_opener_register (fo, 10);
	CHECK (go_file_opener_for_id ("test-app-opener") == fo);
	list = go_get_file_openers ();
	CHECK (g_list_find (list, fo) != NULL);

	/* Encoding dependent openers.  */
	suffixes = g_slist_append (NULL, g_strdup ("tst2"));
	fo2 = go_file_opener_new_with_enc ("test-app-opener-enc", "Enc opener",
					   suffixes, NULL,
					   test_opener_probe,
					   test_opener_open_with_enc);
	CHECK (fo2 != NULL);
	CHECK (go_file_opener_is_encoding_dependent (fo2));
	go_file_opener_register (fo2, 20);
	input = gsf_input_memory_new ((const guint8 *) "x", 1, FALSE);
	go_file_opener_open (fo2, "UTF-8", ioc, NULL, input);
	CHECK (opener_enc_opens == 1);
	g_object_unref (input);

	/* Savers.  */
	fs = go_file_saver_new ("test-app-saver", "tst", "Test saver",
				GO_FILE_FL_AUTO, test_saver_save);
	CHECK (fs != NULL);
	CHECK (g_strcmp0 (go_file_saver_get_id (fs), "test-app-saver") == 0);
	CHECK (g_strcmp0 (go_file_saver_get_extension (fs), "tst") == 0);
	CHECK (g_strcmp0 (go_file_saver_get_description (fs), "Test saver") == 0);
	CHECK (go_file_saver_get_format_level (fs) == GO_FILE_FL_AUTO);
	CHECK (go_file_saver_get_save_scope (fs) == GO_FILE_SAVE_WORKBOOK);
	go_file_saver_set_save_scope (fs, GO_FILE_SAVE_SHEET);
	CHECK (go_file_saver_get_save_scope (fs) == GO_FILE_SAVE_SHEET);
	go_file_saver_get_mime_type (fs);
	go_file_saver_set_overwrite_files (fs, TRUE);

	{
		GError *error = NULL;

		go_file_saver_set_export_options (fs, NULL, NULL, &error);
		if (error != NULL)
			g_error_free (error);
	}

	{
		GsfOutput *output = gsf_output_memory_new ();

		go_file_saver_save (fs, ioc, NULL, output);
		CHECK (saver_saves == 1);
		g_object_unref (output);
	}

	go_file_saver_register (fs);
	CHECK (go_file_saver_for_id ("test-app-saver") == fs);
	CHECK (go_file_saver_for_file_name ("x.tst") == fs);
	go_file_saver_for_mime_type ("application/x-goffice-test");
	list = go_get_file_savers ();
	CHECK (g_list_find (list, fs) != NULL);

	go_file_saver_register_as_default (fs, 10);
	CHECK (go_file_saver_get_default () == fs);

	fs2 = go_file_saver_new ("test-app-saver2", "tst2", "Test saver 2",
				 GO_FILE_FL_MANUAL, test_saver_save);
	CHECK (fs2 != NULL);
	go_file_saver_register_as_default (fs2, 90);
	CHECK (go_file_saver_get_default () == fs2);

	go_file_saver_unregister (fs2);
	CHECK (go_file_saver_for_id ("test-app-saver2") == NULL);
	go_file_saver_unregister (fs);
	CHECK (go_file_saver_for_id ("test-app-saver") == NULL);
	go_file_opener_unregister (fo2);
	CHECK (go_file_opener_for_id ("test-app-opener-enc") == NULL);
	go_file_opener_unregister (fo);
	CHECK (go_file_opener_for_id ("test-app-opener") == NULL);

	g_object_unref (fo2);
	g_object_unref (fo);
	g_object_unref (fs2);
	g_object_unref (fs);
	g_object_unref (ioc);
	g_object_unref (cc);
}

/* ------------------------------------------------------------------------- */
/* Plugins                                                                   */
/* ------------------------------------------------------------------------- */

static void
test_plugins (void)
{
	const char *srcdir = g_getenv ("GOFFICE_TEST_SRCDIR");
	const char *builddir = g_getenv ("GOFFICE_TEST_BUILDDIR");
	GSList *dirs = NULL;
	GSList *plugins, *l;
	GHashTable *seen;
	GOPlugin *plugin;

	if (srcdir == NULL || *srcdir == '\0')
		srcdir = "..";
	if (builddir == NULL || *builddir == '\0')
		builddir = "..";

	{
		char *sys_plugins = go_plugins_get_plugin_dir ();
		char *extern_plugins = g_strdup (go_sys_extern_plugin_dir ());
		char *sys_real = g_canonicalize_filename (sys_plugins, NULL);
		char *extern_real = g_canonicalize_filename (extern_plugins, NULL);
		char *src_plugins = g_build_filename (srcdir, "plugins", NULL);
		char *build_plugins = g_build_filename (builddir, "plugins", NULL);
		char *src_real = g_canonicalize_filename (src_plugins, NULL);
		char *build_real = g_canonicalize_filename (build_plugins, NULL);
		char *build_kept = NULL;

		/* Skip directories the plugin machinery scans anyway.  */
		if (g_strcmp0 (src_real, sys_real) == 0 ||
		    g_strcmp0 (src_real, extern_real) == 0) {
			g_free (src_plugins);
			src_plugins = NULL;
		}
		if (g_strcmp0 (build_real, sys_real) == 0 ||
		    g_strcmp0 (build_real, extern_real) == 0)
			build_kept = NULL;
		else if (g_strcmp0 (build_real, src_real) != 0)
			build_kept = build_plugins;

		if (src_plugins != NULL)
			dirs = g_slist_append (dirs, src_plugins);
		if (build_kept != NULL)
			dirs = g_slist_append (dirs, build_kept);
		else
			g_free (build_plugins);

		g_free (sys_plugins);
		g_free (extern_plugins);
		g_free (sys_real);
		g_free (extern_real);
		g_free (src_real);
		g_free (build_real);
	}

	go_plugins_init (NULL, NULL, NULL, dirs, TRUE,
			 GO_TYPE_PLUGIN_LOADER_MODULE);

	plugins = go_plugins_get_available_plugins ();
	if (plugins == NULL) {
		skip ("plugin tests (no plugins found)");
		return;
	}

	seen = g_hash_table_new (g_str_hash, g_str_equal);
	plugin = NULL;

	/* The same directory can be scanned twice in an uninstalled
	 * build, so use the canonical object for each id and skip the
	 * duplicate.  */
	for (l = plugins; l != NULL; l = l->next) {
		const char *id = go_plugin_get_id (l->data);
		GOPlugin *p = go_plugins_get_plugin_by_id (id);
		GSList *services, *s;

		if (p == NULL || g_hash_table_contains (seen, id))
			continue;
		g_hash_table_add (seen, (gpointer) id);

		CHECK (go_plugin_get_name (p) != NULL);
		CHECK (go_plugin_get_description (p) != NULL);
		CHECK (go_plugin_get_dir_name (p) != NULL);
		go_plugin_get_textdomain (p);
		go_plugin_get_dependencies_ids (p);
		go_plugin_get_loader (p);

		if (!go_plugin_is_active (p))
			continue;

		if (go_plugin_is_loaded (p)) {
			CHECK (go_plugin_get_loader (p) != NULL);
			go_plugin_get_type_module (p);
		}

		if (plugin == NULL)
			plugin = p;

		services = go_plugin_get_services (p);
		for (s = services; s != NULL; s = s->next) {
			GOPluginService *service = s->data;

			CHECK (go_plugin_service_get_id (service) != NULL);
			CHECK (go_plugin_service_get_description (service) != NULL);
			CHECK (go_plugin_service_get_plugin (service) == p);
			if (go_plugin_is_loaded (p))
				go_plugin_service_get_cbs (service);
		}
	}
	g_hash_table_destroy (seen);

	if (plugin == NULL) {
		skip ("plugin tests (no active plugins)");
		return;
	}

	/* A bare module loader has no attributes, so loading must fail
	 * gracefully.  */
	{
		GOPluginLoader *loader =
			g_object_new (GO_TYPE_PLUGIN_LOADER_MODULE, NULL);
		GOErrorInfo *error = NULL;

		go_plugin_loader_set_plugin (loader, plugin);
		go_plugin_loader_load_base (loader, &error);
		CHECK (error != NULL);
		if (error != NULL)
			go_error_info_free (error);
		error = NULL;
		go_plugin_loader_unload_base (loader, &error);
		if (error != NULL)
			go_error_info_free (error);
		g_object_unref (loader);
	}

	/* Register and remove a loader id.  */
	{
		GSList *services = go_plugin_get_services (plugin);

		if (services != NULL) {
			go_plugins_register_loader ("test-app-loader", services->data);
			go_plugins_unregister_loader ("test-app-loader");
		}
	}

	/* Marking for deactivation.  */
	go_plugin_db_mark_plugin_for_deactivation (plugin, TRUE);
	CHECK (go_plugin_db_is_plugin_marked_for_deactivation (plugin));
	go_plugin_db_mark_plugin_for_deactivation (plugin, FALSE);
	CHECK (!go_plugin_db_is_plugin_marked_for_deactivation (plugin));

	/* Deactivate and activate again; this exercises the loaders.  */
	if (go_plugin_can_deactivate (plugin)) {
		GOErrorInfo *error = NULL;

		go_plugin_deactivate (plugin, &error);
		if (error != NULL)
			go_error_info_free (error);
		CHECK (!go_plugin_is_active (plugin));

		error = NULL;
		go_plugin_activate (plugin, &error);
		if (error != NULL)
			go_error_info_free (error);
		CHECK (go_plugin_is_active (plugin));
	}

	go_plugin_use_ref (plugin);
	go_plugin_use_unref (plugin);

	/* Rescan.  */
	{
		GOErrorInfo *error = NULL;
		GSList *new_plugins = NULL;

		go_plugins_rescan (&error, &new_plugins);
		if (error != NULL)
			go_error_info_free (error);
		g_slist_free (new_plugins);
	}

	go_plugins_get_plugin_dir ();

	go_plugins_shutdown ();
}

/* ------------------------------------------------------------------------- */

int
main (G_GNUC_UNUSED int argc, G_GNUC_UNUSED char **argv)
{
	GString *passes;

	libgoffice_init ();

	passes = g_string_new ("error info");
	test_error_info ();

	g_string_append (passes, ", cmd context");
	test_cmd_context ();

	g_string_append (passes, ", io context");
	test_io_context ();

	g_string_append (passes, ", conf");
	test_conf ();

	g_string_append (passes, ", doc");
	test_doc ();

	g_string_append (passes, ", doc control");
	test_doc_control ();

	g_string_append (passes, ", file registry");
	test_file_registry ();

	g_string_append (passes, ", plugins");
	test_plugins ();

	g_print ("test-app: exercised %s\n", passes->str);
	g_string_free (passes, TRUE);

	libgoffice_shutdown ();

	if (skips)
		g_print ("test-app: %d group(s) skipped.\n", skips);
	if (failures)
		g_printerr ("%d test-app test(s) failed.\n", failures);

	return failures ? 1 : 0;
}
