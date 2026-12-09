#include "ofMain.h"
#include <gtk/gtk.h>

#ifndef OF_USING_GTK
#error This regression test requires OF's GTK file dialogs
#endif

namespace {
int cancelledDialogs = 0;

gboolean cancelDialog(gpointer) {
    GList * windows = gtk_window_list_toplevels();
    bool cancelled = false;
    for (GList * item = windows; item; item = item->next) {
        if (GTK_IS_FILE_CHOOSER_DIALOG(item->data) && gtk_widget_get_mapped(GTK_WIDGET(item->data))) {
            gtk_dialog_response(GTK_DIALOG(item->data), GTK_RESPONSE_CANCEL);
            ++cancelledDialogs;
            cancelled = true;
            break;
        }
    }
    g_list_free(windows);
    return cancelled ? G_SOURCE_REMOVE : G_SOURCE_CONTINUE;
}
}

int main() {
    ofInit();
    ofSetDataPathRoot("./");

    // Pull the bundled PNG implementation into the executable and check that
    // hiding its exports still allows OF to encode and decode images.
    ofPixels source;
    source.allocate(16, 16, OF_PIXELS_RGB);
    source.setColor(ofColor(31, 127, 223));
    ofPixels loaded;
    if (!ofSaveImage(source, "roundtrip.png") || !ofLoadImage(loaded, "roundtrip.png") ||
        loaded.getWidth() != 16 || loaded.getHeight() != 16 ||
        loaded.getColor(0, 0) != source.getColor(0, 0)) {
        std::cerr << "OF PNG round trip failed" << std::endl;
        return 1;
    }
    std::cout << "OF_PNG_ROUNDTRIP:PASS" << std::endl;

    // Exercise the system PNG loader too, regardless of the installed icon
    // theme. It must not bind to OF's bundled static libpng symbols (#8693).
    GError * error = nullptr;
    GdkPixbuf * pixbuf = gdk_pixbuf_new_from_file("roundtrip.png", &error);
    if (!pixbuf) {
        std::cerr << "GTK PNG decode failed: " << (error ? error->message : "unknown error") << std::endl;
        g_clear_error(&error);
        return 1;
    }
    g_object_unref(pixbuf);
    std::cout << "GTK_PNG_DECODE:PASS" << std::endl;

    // OF starts GTK's main loop; the timer cancels each actual dialog there.
    // The outer timeout in the runner catches initialization or modal hangs.
    g_timeout_add(500, cancelDialog, nullptr);
    auto open = ofSystemLoadDialog("OF regression: open", false, ".");
    g_timeout_add(500, cancelDialog, nullptr);
    auto folder = ofSystemLoadDialog("OF regression: folder", true, ".");
    g_timeout_add(500, cancelDialog, nullptr);
    auto save = ofSystemSaveDialog("roundtrip.png", "OF regression: save");
    if (cancelledDialogs != 3 || open.bSuccess || folder.bSuccess || save.bSuccess) {
        std::cerr << "Expected three cancelled file dialogs" << std::endl;
        return 1;
    }
    std::cout << "OF_FILE_DIALOGS:PASS" << std::endl;
    return 0;
}
