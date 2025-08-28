#include <gtk/gtk.h>

#include "bitmap.h"
#include "poly.h"

#define IMGFILE "test2.png"
// #define IMGFILE "awful.png"

/* Surface to store current scribbles */
static cairo_surface_t *surface = NULL;

GtkWidget *window;

bitmap_t *mask;
poly_t *poly;



static void clear_surface(void)
{
        cairo_t *cr;

        cr = cairo_create(surface);
        cairo_set_source_rgb(cr, 0, 0, 1);
        cairo_paint(cr);

        cairo_destroy(cr);
}

/* Create a new surface of the appropriate size to store our scribbles */
static void resize_cb(GtkWidget *widget, int width, int height, gpointer data)
{
/*        if (gtk_native_get_surface(gtk_widget_get_native(widget))) {
                surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                        gtk_widget_get_width(widget),
                        gtk_widget_get_height(widget));

                clear_surface();
        }
*/
}


/* Redraw the screen from the surface. Note that the draw
 * callback receives a ready-to-be-used cairo_t that is already
 * clipped to only draw the exposed areas of the widget
 */
static void draw_cb(GtkDrawingArea *drawing_area, cairo_t *cr,
                    int width, int height, gpointer data)
{
/*        for (int i = 0; i < N; i++) {
                cairo_rectangle(cr, testx[i], testy[i], 2, 2);
                cairo_fill(cr);
        }
        cairo_set_source_rgb(cr, 1, 0, 0); */

/*        for (int x = 0; x < mbm.width; x++) {
                for (int y = 0; y < mbm.height; y++) {
                        cairo_set_source_rgb(cr, PIX(&mbm, x, y), PIX(&mbm, x, y),
                                             PIX(&mbm, x, y));
                        cairo_rectangle(cr, x, y, x, y);
                        cairo_fill(cr);
                }
        }
*/// flush to ensure all writing to the image was done
  cairo_surface_flush (surface);

  // modify the image
  unsigned char *sdata = cairo_image_surface_get_data (surface);
  int swidth = cairo_image_surface_get_width (surface);
  int sheight = cairo_image_surface_get_height (surface);
  int stride = cairo_image_surface_get_stride (surface);

        for (int y = 0; y < mask->height; y++) {
                for (int x = 0; x < mask->width; x++) {
                        unsigned char c = PIX(mask, x, y);
                        *(&sdata[y*stride] + 4*x + 0) = c;
                        *(&sdata[y*stride] + 4*x + 1) = c;
                        *(&sdata[y*stride] + 4*x + 2) = c;
                        *(&sdata[y*stride] + 4*x + 3) = c;
                }
        }

        printf("stride = %d\n", stride);
  // mark the image dirty so Cairo clears its caches.
  cairo_surface_mark_dirty (surface);

        cairo_set_source_surface(cr, surface, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
        cairo_paint(cr);

        cairo_set_source_rgb(cr, 1, 1, 0);

        cairo_move_to(cr, poly->points[0].x, poly->points[0].y);
        cairo_set_line_width(cr, 1.0);
        for (int i = 1; i < poly->npoints; i++) {
                cairo_line_to(cr, poly->points[i].x+0.5, poly->points[i].y+0.5);
//                cairo_fill(cr);
        }
        cairo_line_to(cr, poly->points[0].x, poly->points[0].y);
        cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);
        cairo_stroke(cr);


}


static double start_x;
static double start_y;

static void drag_begin(GtkGestureDrag *gesture, double x, double y,
                       GtkWidget *area)
{
}


static void drag_update(GtkGestureDrag *gesture, double x, double y,
                        GtkWidget *area)
{
}

static void drag_end(GtkGestureDrag *gesture, double x, double y,
                     GtkWidget *area)
{
}

// Function to open a dialog box with a message
void
quick_message (GtkWindow *parent, gchar *message)
{
GtkWidget *dialog;

GtkDialogFlags flags = GTK_DIALOG_DESTROY_WITH_PARENT | GTK_DIALOG_MODAL;
dialog = gtk_message_dialog_new (parent,
                                 flags,
                                 GTK_MESSAGE_ERROR,
                                 GTK_BUTTONS_CLOSE,
                                 "Info",
                                message);
// Destroy the dialog when the user responds to it
// (e.g. clicks a button)

g_signal_connect (dialog, "response",
                  G_CALLBACK (gtk_window_destroy),
                  NULL);
gtk_widget_show(dialog);
}


static void pressed(GtkGestureClick *gesture, int n_press, double x,
                    double y, GtkWidget *area)
{
        printf("%d, %d\n", (int)x, (int)y);
        if (poly_contains(poly, x, y)) {
                quick_message(GTK_WINDOW(window), "inside!");
        }
        bitmap_flood_fill(mask, (int)x, (int)y, 0x33);
        gtk_widget_queue_draw(area);
}

static void close_window(void)
{
        if (surface) {
                cairo_surface_destroy(surface);
        }
}

static void activate(GtkApplication *app, gpointer user_data)
{
        GtkWidget *frame;
        GtkWidget *drawing_area;
        GtkGesture *drag;
        GtkGesture *press;


        window = gtk_application_window_new(app);
        gtk_window_set_title(GTK_WINDOW(window), "Drawing Area");

        g_signal_connect(window, "destroy", G_CALLBACK(close_window), NULL);

        frame = gtk_frame_new(NULL);
        gtk_window_set_child(GTK_WINDOW(window), frame);

        drawing_area = gtk_drawing_area_new();
        /* set a minimum size */
        gtk_widget_set_size_request(drawing_area, 640, 480);

        gtk_frame_set_child(GTK_FRAME(frame), drawing_area);

        gtk_drawing_area_set_draw_func(
                GTK_DRAWING_AREA(drawing_area), draw_cb, NULL, NULL);

        g_signal_connect_after(
                drawing_area, "resize", G_CALLBACK(resize_cb), NULL);

        drag = gtk_gesture_drag_new();
        gtk_gesture_single_set_button(
                GTK_GESTURE_SINGLE(drag), GDK_BUTTON_PRIMARY);
        gtk_widget_add_controller(drawing_area, GTK_EVENT_CONTROLLER(drag));
        g_signal_connect(
                drag, "drag-begin", G_CALLBACK(drag_begin), drawing_area);
        g_signal_connect(
                drag, "drag-update", G_CALLBACK(drag_update), drawing_area);
        g_signal_connect(
                drag, "drag-end", G_CALLBACK(drag_end), drawing_area);

        press = gtk_gesture_click_new();
        gtk_gesture_single_set_button(
                GTK_GESTURE_SINGLE(press), GDK_BUTTON_SECONDARY);
        gtk_widget_add_controller(
                drawing_area, GTK_EVENT_CONTROLLER(press));

        g_signal_connect(press, "pressed", G_CALLBACK(pressed), drawing_area);

        surface = cairo_image_surface_create_from_png(IMGFILE);
        gtk_window_present(GTK_WINDOW(window));

}

int main (int argc, char **argv)
{
  GtkApplication *app;
  int status;

        mask = bitmap_load_from_file(IMGFILE);

        if (!mask) {
                // printf("%s\n", stbi_failure_reason());
                printf("Could not load file. (Only supporting 1 channel 8-bit greyscale)");
                goto endprog;
        }

        /* make it bw */
        for (int i = 0; i < mask->width * mask->height; i++) {
                if (mask->data[i] != 0) {
                        mask->data[i] = 0xFF;
                }
        }

        poly = poly_scan(mask);

  app = gtk_application_new("org.gtk.example", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
  status = g_application_run(G_APPLICATION(app), argc, argv);
  g_object_unref(app);


endprog:
        bitmap_free(mask);
        poly_free(poly);

  return status;
}

