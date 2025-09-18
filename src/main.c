#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#include "ast/AbstractExpresion.h"
#include "ast/ast_dump.h"
#include "context/context.h"
#include "context/tablaSimbolos.h"
#include "context/errores.h"
#include "runtime/run.h"

int yyparse(void);
extern AbstractExpresion* ast_root;
extern void yy_switch_to_buffer(void* new_buffer);
extern void* yy_scan_bytes(const char* bytes, int len);
extern void yy_delete_buffer(void* b);

static void set_text(GtkWidget* tv, const char* text) {
    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
    gtk_text_buffer_set_text(buf, text ? text : "", -1);
}

static char* get_text(GtkWidget* tv) {
    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
    GtkTextIter s, e;
    gtk_text_buffer_get_start_iter(buf, &s);
    gtk_text_buffer_get_end_iter(buf, &e);
    return gtk_text_buffer_get_text(buf, &s, &e, FALSE);
}

static void ejecutar_codigo(GtkWidget* text_code, GtkWidget* text_console, GtkWidget* status) {
    /* Asegurar punto decimal y parsing correcto para floats/doubles en esta ejecución */
    setlocale(LC_NUMERIC, "C");
    char* code = get_text(text_code);
    if (!code) return;
    /* Limpiar errores ANTES de parsear para recolectar sintácticos y semánticos juntos */
    resetRegistroErrores();
    void* buf = yy_scan_bytes(code, (int)strlen(code));
    yy_switch_to_buffer(buf);
    int rc = yyparse();
    yy_delete_buffer(buf);

    if (rc != 0 || !ast_root) {
        set_text(text_console, "Error de parseo\n");
        gtk_label_set_text(GTK_LABEL(status), "Error");
        g_free(code);
        return;
    }
    Context* ctx = nuevoContext(NULL);
    /* Limpiar registro de símbolos previo a la ejecución (errores ya se reinició antes) */
    resetRegistroSimbolos();
    char* out = NULL; size_t len = 0;
    FILE* mem = open_memstream(&out, &len);
    ctx->archivo = mem;
    ejecutarPrograma(ast_root, ctx);
    fflush(mem); fclose(mem);
    set_text(text_console, out ? out : "");
    gtk_label_set_text(GTK_LABEL(status), "Ejecución OK");
    free(out);
    g_free(code);
        /* Generar dump AST textual y guardarlo en un archivo para la GUI */
        char* astTxt = dumpASTText(ast_root);
        if (astTxt) {
            FILE* f = fopen("ast.txt", "w");
            if (f) { fputs(astTxt, f); fclose(f); }
            free(astTxt);
        }
        char* astDot = dumpASTDot(ast_root);
        if (astDot) {
            FILE* f2 = fopen("ast.dot", "w");
            if (f2) { fputs(astDot, f2); fclose(f2); }
            free(astDot);
        }
}

typedef struct {
    GtkWidget* text_code;
    GtkWidget* text_console;
    GtkWidget* status;
    GtkWidget* window;
} WidgetsRefs;

static void on_run(GtkButton* btn, gpointer user_data) {
    WidgetsRefs* w = (WidgetsRefs*)user_data;
    ejecutar_codigo(w->text_code, w->text_console, w->status);
}

static void on_open(GtkButton* btn, gpointer user_data) {
    WidgetsRefs* w = (WidgetsRefs*)user_data;
    GtkWidget* window = w->window;
    GtkWidget* text_code = w->text_code;
    GtkWidget* status = w->status;
    GtkWidget* dlg = gtk_file_chooser_dialog_new("Abrir", GTK_WINDOW(window), GTK_FILE_CHOOSER_ACTION_OPEN,
        "Cancelar", GTK_RESPONSE_CANCEL, "Abrir", GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char* filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        FILE* f = fopen(filename, "rb");
        if (f) {
            fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
            char* buf = (char*)malloc((size_t)sz + 1); size_t rd = fread(buf, 1, (size_t)sz, f); buf[rd] = '\0'; fclose(f);
            set_text(text_code, buf); free(buf);
            gtk_label_set_text(GTK_LABEL(status), "Archivo cargado");
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static gboolean tiene_graphviz() {
    int r = system("dot -V > /dev/null 2>&1");
    return r == 0;
}

static void generar_png_desde_dot(const char* dotPath, const char* pngPath, GtkWidget* statusLbl) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "dot -Tpng '%s' -o '%s'", dotPath, pngPath);
    int rc = system(cmd);
    if (statusLbl) gtk_label_set_text(GTK_LABEL(statusLbl), rc==0?"AST PNG generado":"Error al generar PNG (instala graphviz)");
}

static void on_generar_png(GtkButton* btn, gpointer user_data) {
    GtkWidget** arr = (GtkWidget**)user_data; /* arr[0]=status, arr[1]=tv_ast */
    if (!g_file_test("ast.dot", G_FILE_TEST_EXISTS)) {
        gtk_label_set_text(GTK_LABEL(arr[0]), "No hay ast.dot");
        return;
    }
    if (!tiene_graphviz()) {
        gtk_label_set_text(GTK_LABEL(arr[0]), "Graphviz no instalado");
        return;
    }
    generar_png_desde_dot("ast.dot", "ast.png", arr[0]);
}

static void on_reports(GtkButton* btn, gpointer user_data) {
    WidgetsRefs* w = (WidgetsRefs*)user_data;
    GtkWidget* rwin = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(rwin), "Reportes");
    gtk_window_set_default_size(GTK_WINDOW(rwin), 700, 500);
    gtk_window_set_transient_for(GTK_WINDOW(rwin), GTK_WINDOW(w->window));
    gtk_window_set_modal(GTK_WINDOW(rwin), FALSE);

    GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(rwin), vbox);

    GtkWidget* notebook = gtk_notebook_new();
    gtk_box_pack_start(GTK_BOX(vbox), notebook, TRUE, TRUE, 0);

    // Errores
    GtkWidget* tv_err = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv_err), TRUE);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv_err), FALSE);
    GtkWidget* sc_err = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sc_err), tv_err);
    GtkWidget* lbl_err = gtk_label_new("Errores");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sc_err, lbl_err);
    // cargar errores alineados
    char* err_txt = dumpRegistroErroresAligned();
    set_text(tv_err, err_txt ? err_txt : "");
    free(err_txt);

    // Símbolos
    GtkWidget* tv_sym = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv_sym), TRUE);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv_sym), FALSE);
    GtkWidget* sc_sym = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sc_sym), tv_sym);
    GtkWidget* lbl_sym = gtk_label_new("Símbolos");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sc_sym, lbl_sym);
    // cargar símbolos alineados
    char* sym_txt = dumpRegistroSimbolosAligned();
    set_text(tv_sym, sym_txt ? sym_txt : "");
    free(sym_txt);

    // AST
    GtkWidget* box_ast = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget* toolbar_ast = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* btn_ast_refresh = gtk_button_new_with_label("Refrescar AST");
    GtkWidget* btn_ast_png = gtk_button_new_with_label("Generar PNG");
    gtk_box_pack_start(GTK_BOX(toolbar_ast), btn_ast_refresh, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar_ast), btn_ast_png, FALSE, FALSE, 0);
    GtkWidget* tv_ast = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv_ast), TRUE);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv_ast), FALSE);
    GtkWidget* sc_ast = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sc_ast), tv_ast);
    gtk_box_pack_start(GTK_BOX(box_ast), toolbar_ast, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box_ast), sc_ast, TRUE, TRUE, 0);
    GtkWidget* lbl_ast = gtk_label_new("AST");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), box_ast, lbl_ast);

    // cargar AST textual si existe
    if (g_file_test("ast.txt", G_FILE_TEST_EXISTS)) {
        FILE* fa = fopen("ast.txt", "rb");
        if (fa) {
            fseek(fa, 0, SEEK_END); long sz = ftell(fa); fseek(fa, 0, SEEK_SET);
            char* buf = malloc((size_t)sz + 1); size_t rd = fread(buf,1,(size_t)sz,fa); buf[rd]='\0'; fclose(fa);
            set_text(tv_ast, buf);
            free(buf);
        }
    } else {
        set_text(tv_ast, "(Ejecuta código para generar el AST)");
    }
    GtkWidget* statusLbl = w->status; /* reutilizamos la etiqueta de estado principal */
    GtkWidget** data_arr = g_new(GtkWidget*, 2);
    data_arr[0] = statusLbl; data_arr[1] = tv_ast;
    g_signal_connect_swapped(btn_ast_refresh, "clicked", G_CALLBACK(on_reports), user_data); /* reabrir para refrescar simple */
    g_signal_connect(btn_ast_png, "clicked", G_CALLBACK(on_generar_png), data_arr);
    g_object_set_data_full(G_OBJECT(box_ast), "ast_png_data", data_arr, (GDestroyNotify)g_free);

    gtk_widget_show_all(rwin);
}

static void on_app_activate(GtkApplication* gapp, gpointer user_data) {
    GtkWidget* window = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(window), "JavaLang GUI");
    gtk_window_set_default_size(GTK_WINDOW(window), 900, 600);

    GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    GtkWidget* toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget* btn_open = gtk_button_new_with_label("Abrir");
    GtkWidget* btn_run = gtk_button_new_with_label("Ejecutar");
    GtkWidget* btn_reports = gtk_button_new_with_label("Reportes");
    GtkWidget* status = gtk_label_new("Listo");
    gtk_box_pack_start(GTK_BOX(toolbar), btn_open, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), btn_run, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), btn_reports, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(toolbar), status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), toolbar, FALSE, FALSE, 0);

    GtkWidget* paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(vbox), paned, TRUE, TRUE, 0);

    GtkWidget* text_code = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text_code), TRUE);
    GtkWidget* sc1 = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sc1), text_code);

    GtkWidget* text_console = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text_console), TRUE);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_console), FALSE);
    GtkWidget* sc2 = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sc2), text_console);

    gtk_paned_pack1(GTK_PANED(paned), sc1, TRUE, FALSE);
    gtk_paned_pack2(GTK_PANED(paned), sc2, TRUE, FALSE);

    WidgetsRefs* w = g_new0(WidgetsRefs, 1);
    w->text_code = text_code;
    w->text_console = text_console;
    w->status = status;
    w->window = window;
    
    g_signal_connect(btn_run, "clicked", G_CALLBACK(on_run), w);
    g_signal_connect(btn_open, "clicked", G_CALLBACK(on_open), w);
    g_signal_connect(btn_reports, "clicked", G_CALLBACK(on_reports), w);
    // liberar la estructura cuando la ventana se destruya
    g_object_set_data_full(G_OBJECT(window), "widgets_refs", w, (GDestroyNotify)g_free);

    gtk_widget_show_all(window);
}

int main(int argc, char** argv) {
    setlocale(LC_ALL, "C");
    GtkApplication* app = gtk_application_new("org.javalang.gui", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_app_activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}