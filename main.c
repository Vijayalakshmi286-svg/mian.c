#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define WIDTH 80
#define HEIGHT 24
#define MAX_OBJECTS 100
// ==========================================
// DATA STRUCTURES & CONFIG
// ==========================================
typedef enum {
    SHAPE_LINE,
    SHAPE_RECTANGLE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeType;
typedef struct {
    int id;
    ShapeType type;
    int x1, y1;      // First coordinate (start point, center, or vertex 1)
    int x2, y2;      // Second coordinate (end point, width/height, or vertex 2)
    int x3, y3;      // Third coordinate (vertex 3 for triangle)
    int r;           // Radius for circle
    char draw_char;  // Drawing character (usually '*')
} Shape;
// Global State
Shape objects[MAX_OBJECTS];
int object_count = 0;
int next_id = 1;
char canvas[HEIGHT][WIDTH];
char current_bg = '_'; // Default background character is '_'
// ==========================================
// RASTERIZATION & DRAWING FUNCTIONS
// ==========================================
// Initialize the canvas with the background character
void init_canvas(char canvas[HEIGHT][WIDTH], char bg_char) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            canvas[y][x] = bg_char;
        }
    }
}
// Draw a pixel on the canvas, handling boundary checks and Y-axis inversion (bottom-left origin)
void draw_pixel(char canvas[HEIGHT][WIDTH], int x, int y, char c) {
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
        // y is 0 at the bottom, so row index is HEIGHT - 1 - y
        canvas[HEIGHT - 1 - y][x] = c;
    }
}
// Bresenham's Line Algorithm
void draw_line(char canvas[HEIGHT][WIDTH], int x1, int y1, int x2, int y2, char c) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1;
    int sy = y1 < y2 ? 1 : -1;
    int err = dx - dy;
    while (1) {
        draw_pixel(canvas, x1, y1, c);
        if (x1 == x2 && y1 == y2) {
            break;
        }
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}
// Circle Drawing Algorithm using Aspect-Ratio-Corrected distance calculation
void draw_circle(char canvas[HEIGHT][WIDTH], int cx, int cy, int r, char c) {
    double aspect = 2.0; // Terminal character width is roughly half of its height
    int min_x = cx - (int)(r * aspect) - 1;
    int max_x = cx + (int)(r * aspect) + 1;
    int min_y = cy - r - 1;
    int max_y = cy + r + 1;
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            double dx = (x - cx) / aspect;
            double dy = y - cy;
            double dist = sqrt(dx * dx + dy * dy);
            // Check if coordinates lie on the circle perimeter with thickness adjustment
            if (dist >= (double)r - 0.6 && dist <= (double)r + 0.6) {
                draw_pixel(canvas, x, y, c);
            }
        }
    }
}
// Draw a rectangle using four line segments
void draw_rectangle(char canvas[HEIGHT][WIDTH], int x, int y, int w, int h, char c) {
    if (w <= 0 || h <= 0) return;
    draw_line(canvas, x, y, x + w - 1, y, c);                 // Bottom edge
    draw_line(canvas, x, y + h - 1, x + w - 1, y + h - 1, c); // Top edge
    draw_line(canvas, x, y, x, y + h - 1, c);                 // Left edge
    draw_line(canvas, x + w - 1, y, x + w - 1, y + h - 1, c); // Right edge
}
// Draw a triangle using three line segments connecting the vertices
void draw_triangle(char canvas[HEIGHT][WIDTH], int x1, int y1, int x2, int y2, int x3, int y3, char c) {
    draw_line(canvas, x1, y1, x2, y2, c);
    draw_line(canvas, x2, y2, x3, y3, c);
    draw_line(canvas, x3, y3, x1, y1, c);
}
// Reset the canvas and rasterize all stored shapes in order
void render_canvas(char canvas[HEIGHT][WIDTH], Shape objects[], int object_count, char bg_char) {
    init_canvas(canvas, bg_char);
    for (int i = 0; i < object_count; i++) {
        Shape obj = objects[i];
        switch (obj.type) {
            case SHAPE_LINE:
                draw_line(canvas, obj.x1, obj.y1, obj.x2, obj.y2, obj.draw_char);
                break;
            case SHAPE_RECTANGLE:
                draw_rectangle(canvas, obj.x1, obj.y1, obj.x2, obj.y2, obj.draw_char);
                break;
            case SHAPE_CIRCLE:
                draw_circle(canvas, obj.x1, obj.y1, obj.r, obj.draw_char);
                break;
            case SHAPE_TRIANGLE:
                draw_triangle(canvas, obj.x1, obj.y1, obj.x2, obj.y2, obj.x3, obj.y3, obj.draw_char);
                break;
        }
    }
}
// Display canvas with coordinate scale framework
void display_canvas(char canvas[HEIGHT][WIDTH]) {
    // Print top frame border
    printf("     +");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("+\n");
    // Print canvas rows, with vertical coordinate prefix
    for (int y = HEIGHT - 1; y >= 0; y--) {
        printf("  %2d |", y);
        for (int x = 0; x < WIDTH; x++) {
            printf("%c", canvas[HEIGHT - 1 - y][x]);
        }
        printf("|\n");
    }
    // Print bottom frame border
    printf("     +");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("+\n");
    // Print X-axis coordinate labels (tens digit)
    printf("      ");
    for (int x = 0; x < WIDTH; x++) {
        if (x % 10 == 0) {
            printf("%d", x / 10);
        } else {
            printf(" ");
        }
    }
    printf("\n");
    // Print X-axis coordinate labels (ones digit)
    printf("      ");
    for (int x = 0; x < WIDTH; x++) {
        printf("%d", x % 10);
    }
    printf("\n\n");
}
// ==========================================
// INTERACTIVE SHELL & INTERFACE HELPERS
// ==========================================
// Helper function to read a robust integer within a range
int read_int(const char *prompt, int min_val, int max_val) {
    char buf[100];
    int val;
    while (1) {
        printf("%s", prompt);
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            continue;
        }
        if (sscanf(buf, "%d", &val) == 1) {
            if (val >= min_val && val <= max_val) {
                return val;
            }
        }
        printf("\x1b[31mInvalid input. Enter an integer between %d and %d.\x1b[0m\n", min_val, max_val);
    }
}
// Helper to read an integer with a default value (when pressing Enter)
int read_int_default(const char *prompt, int min_val, int max_val, int default_val) {
    char buf[100];
    int val;
    while (1) {
        printf("%s [%d]: ", prompt, default_val);
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return default_val;
        }
        // Remove trailing newline
        buf[strcspn(buf, "\n")] = 0;
        if (strlen(buf) == 0) {
            return default_val;
        }
        if (sscanf(buf, "%d", &val) == 1) {
            if (val >= min_val && val <= max_val) {
                return val;
            }
        }
        printf("\x1b[31mInvalid input. Enter an integer between %d and %d, or press Enter.\x1b[0m\n", min_val, max_val);
    }
}
// Helper to read a drawing character with a default
char read_char_default(const char *prompt, char default_val) {
    char buf[100];
    while (1) {
        printf("%s [%c]: ", prompt, default_val);
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return default_val;
        }
        buf[strcspn(buf, "\n")] = 0;
        if (strlen(buf) == 0) {
            return default_val;
        }
        if (strlen(buf) == 1 && buf[0] >= 32 && buf[0] <= 126) {
            return buf[0];
        }
        printf("\x1b[31mInvalid input. Enter a single printable character.\x1b[0m\n");
    }
}
// Find a shape index by its ID. Returns -1 if not found.
int find_shape_index(int id) {
    for (int i = 0; i < object_count; i++) {
        if (objects[i].id == id) {
            return i;
        }
    }
    return -1;
}
// Display the table of active shapes
void display_objects_table() {
    printf("\x1b[1mActive Canvas Objects (%d/%d):\x1b[0m\n", object_count, MAX_OBJECTS);
    if (object_count == 0) {
        printf("  \x1b[90mNo objects in picture yet. Try adding one!\x1b[0m\n\n");
        return;
    }
    printf("  +----+------------+------------------------------------+-----------+\n");
    printf("  | ID | Shape Type | Geometry Details                   | Draw Char |\n");
    printf("  +----+------------+------------------------------------+-----------+\n");
    for (int i = 0; i < object_count; i++) {
        Shape obj = objects[i];
        char type_str[20];
        char details[50];
        switch (obj.type) {
            case SHAPE_LINE:
                strcpy(type_str, "Line");
                sprintf(details, "(%d, %d) -> (%d, %d)", obj.x1, obj.y1, obj.x2, obj.y2);
                break;
            case SHAPE_RECTANGLE:
                strcpy(type_str, "Rectangle");
                sprintf(details, "Corner: (%d, %d), W: %d, H: %d", obj.x1, obj.y1, obj.x2, obj.y2);
                break;
            case SHAPE_CIRCLE:
                strcpy(type_str, "Circle");
                sprintf(details, "Center: (%d, %d), Radius: %d", obj.x1, obj.y1, obj.r);
                break;
            case SHAPE_TRIANGLE:
                strcpy(type_str, "Triangle");
                sprintf(details, "A:(%d,%d) B:(%d,%d) C:(%d,%d)", obj.x1, obj.y1, obj.x2, obj.y2, obj.x3, obj.y3);
                break;
        }
        printf("  | %2d | %-10s | %-34s |     '%c'   |\n", obj.id, type_str, details, obj.draw_char);
    }
    printf("  +----+------------+------------------------------------+-----------+\n\n");
}
// Add a shape to the editor
void menu_add_shape() {
    if (object_count >= MAX_OBJECTS) {
        printf("\x1b[31mError: Canvas object capacity reached!\x1b[0m\n");
        return;
    }
    printf("\n\x1b[1m--- ADD NEW SHAPE ---\x1b[0m\n");
    printf("1. Line\n");
    printf("2. Rectangle\n");
    printf("3. Circle\n");
    printf("4. Triangle\n");
    int type_sel = read_int("Select Shape Type (1-4): ", 1, 4);
    Shape new_shape;
    new_shape.id = next_id++;
    new_shape.draw_char = '*';
    switch (type_sel) {
        case 1:
            new_shape.type = SHAPE_LINE;
            new_shape.x1 = read_int("Start X (0-79): ", 0, WIDTH - 1);
            new_shape.y1 = read_int("Start Y (0-23): ", 0, HEIGHT - 1);
            new_shape.x2 = read_int("End X (0-79): ", 0, WIDTH - 1);
            new_shape.y2 = read_int("End Y (0-23): ", 0, HEIGHT - 1);
            new_shape.draw_char = read_char_default("Drawing character", '*');
            break;
        case 2:
            new_shape.type = SHAPE_RECTANGLE;
            new_shape.x1 = read_int("Bottom-Left X (0-79): ", 0, WIDTH - 1);
            new_shape.y1 = read_int("Bottom-Left Y (0-23): ", 0, HEIGHT - 1);
            new_shape.x2 = read_int("Width (1-80): ", 1, WIDTH);
            new_shape.y2 = read_int("Height (1-24): ", 1, HEIGHT);
            new_shape.draw_char = read_char_default("Drawing character", '*');
            break;
        case 3:
            new_shape.type = SHAPE_CIRCLE;
            new_shape.x1 = read_int("Center X (0-79): ", 0, WIDTH - 1);
            new_shape.y1 = read_int("Center Y (0-23): ", 0, HEIGHT - 1);
            new_shape.r = read_int("Radius (1-20): ", 1, 20);
            new_shape.draw_char = read_char_default("Drawing character", '*');
            break;
        case 4:
            new_shape.type = SHAPE_TRIANGLE;
            new_shape.x1 = read_int("Vertex 1 X (0-79): ", 0, WIDTH - 1);
            new_shape.y1 = read_int("Vertex 1 Y (0-23): ", 0, HEIGHT - 1);
            new_shape.x2 = read_int("Vertex 2 X (0-79): ", 0, WIDTH - 1);
            new_shape.y2 = read_int("Vertex 2 Y (0-23): ", 0, HEIGHT - 1);
            new_shape.x3 = read_int("Vertex 3 X (0-79): ", 0, WIDTH - 1);
            new_shape.y3 = read_int("Vertex 3 Y (0-23): ", 0, HEIGHT - 1);
            new_shape.draw_char = read_char_default("Drawing character", '*');
            break;
    }
    objects[object_count++] = new_shape;
    printf("\x1b[32mShape %d added successfully!\x1b[0m\n", new_shape.id);
}
// Delete a shape by ID
void menu_delete_shape() {
    if (object_count == 0) {
        printf("\x1b[31mNo objects to delete.\x1b[0m\n");
        return;
    }
    printf("\n\x1b[1m--- DELETE SHAPE ---\x1b[0m\n");
    int id = read_int("Enter Shape ID to delete: ", 1, 9999);
    int idx = find_shape_index(id);
    if (idx == -1) {
        printf("\x1b[31mError: Shape ID %d not found.\x1b[0m\n", id);
        return;
    }
    for (int i = idx; i < object_count - 1; i++) {
        objects[i] = objects[i + 1];
    }
    object_count--;
    printf("\x1b[32mShape %d deleted successfully.\x1b[0m\n", id);
}
// Modify an existing shape by ID
void menu_modify_shape() {
    if (object_count == 0) {
        printf("\x1b[31mNo objects to modify.\x1b[0m\n");
        return;
    }
    printf("\n\x1b[1m--- MODIFY SHAPE ---\x1b[0m\n");
    int id = read_int("Enter Shape ID to modify: ", 1, 9999);
    int idx = find_shape_index(id);
    if (idx == -1) {
        printf("\x1b[31mError: Shape ID %d not found.\x1b[0m\n", id);
        return;
    }
    Shape *obj = &objects[idx];
    printf("\x1b[90mModifying shape %d (Press Enter to keep current values).\x1b[0m\n", id);
    switch (obj->type) {
        case SHAPE_LINE:
            obj->x1 = read_int_default("Start X", 0, WIDTH - 1, obj->x1);
            obj->y1 = read_int_default("Start Y", 0, HEIGHT - 1, obj->y1);
            obj->x2 = read_int_default("End X", 0, WIDTH - 1, obj->x2);
            obj->y2 = read_int_default("End Y", 0, HEIGHT - 1, obj->y2);
            obj->draw_char = read_char_default("Drawing character", obj->draw_char);
            break;
        case SHAPE_RECTANGLE:
            obj->x1 = read_int_default("Bottom-Left X", 0, WIDTH - 1, obj->x1);
            obj->y1 = read_int_default("Bottom-Left Y", 0, HEIGHT - 1, obj->y1);
            obj->x2 = read_int_default("Width", 1, WIDTH, obj->x2);
            obj->y2 = read_int_default("Height", 1, HEIGHT, obj->y2);
            obj->draw_char = read_char_default("Drawing character", obj->draw_char);
            break;
        case SHAPE_CIRCLE:
            obj->x1 = read_int_default("Center X", 0, WIDTH - 1, obj->x1);
            obj->y1 = read_int_default("Center Y", 0, HEIGHT - 1, obj->y1);
            obj->r = read_int_default("Radius", 1, 20, obj->r);
            obj->draw_char = read_char_default("Drawing character", obj->draw_char);
            break;
        case SHAPE_TRIANGLE:
            obj->x1 = read_int_default("Vertex 1 X", 0, WIDTH - 1, obj->x1);
            obj->y1 = read_int_default("Vertex 1 Y", 0, HEIGHT - 1, obj->y1);
            obj->x2 = read_int_default("Vertex 2 X", 0, WIDTH - 1, obj->x2);
            obj->y2 = read_int_default("Vertex 2 Y", 0, HEIGHT - 1, obj->y2);
            obj->x3 = read_int_default("Vertex 3 X", 0, WIDTH - 1, obj->x3);
            obj->y3 = read_int_default("Vertex 3 Y", 0, HEIGHT - 1, obj->y3);
            obj->draw_char = read_char_default("Drawing character", obj->draw_char);
            break;
    }
    printf("\x1b[32mShape %d modified successfully.\x1b[0m\n", id);
}
// Clear all shapes
void menu_clear_canvas() {
    object_count = 0;
    next_id = 1;
    printf("\x1b[32mCanvas cleared.\x1b[0m\n");
}
// Clear screen ANSI command
void clear_screen() {
    printf("\x1b[2J\x1b[H");
}
int main() {
    while (1) {
        clear_screen();
        
        // Title Banner
        printf("\x1b[35m\x1b[1m");
        printf("==================================================================================\n");
        printf("  ____  ____     ____                 _     _             _____     _ _ _             \n");
        printf(" |___ \\|  _ \\   / ___|_ __ __ _ _ __ | |__ (_) ___ ___   | ____| __| (_) |_ ___  _ __ \n");
        printf("   __) | | | | | |  _| '__/ _` | '_ \\| '_ \\| |/ __/ __|  |  _|  / _` | | __/ _ \\| '__|\n");
        printf("  / __/| |_| | | |_| | | | (_| | |_) | | | | | (__\\__ \\  | |___| (_| | | || (_) | |   \n");
        printf(" |_____|____/   \\____|_|  \\__,_| .__/|_| |_|_|\\___|___/  |_____|\\__,_|_|\\__\\___/|_|   \n");
        printf("                               |_|                                                \n");
        printf("==================================================================================\n");
        printf("\x1b[0m");
        // Render & Display Canvas
        render_canvas(canvas, objects, object_count, current_bg);
        display_canvas(canvas);
        // Display shapes list
        display_objects_table();
        // Menu selection
        printf("\x1b[1mOptions Menu:\x1b[0m\n");
        printf("  [1] Add a shape      [2] Delete a shape    [3] Modify a shape\n");
        printf("  [4] Clear canvas     [5] Toggle background [0] Exit Program\n");
        printf("----------------------------------------------------------------------------------\n");
        int selection = read_int("Enter selection: ", 0, 5);
        if (selection == 0) {
            printf("\nExiting. Thank you for using 2D Graphics Editor!\n");
            break;
        }
        switch (selection) {
            case 1:
                menu_add_shape();
                break;
            case 2:
                menu_delete_shape();
                break;
            case 3:
                menu_modify_shape();
                break;
            case 4:
                menu_clear_canvas();
                break;
            case 5:
                if (current_bg == '_') {
                    current_bg = ' ';
                } else if (current_bg == ' ') {
                    current_bg = '.';
                } else {
                    current_bg = '_';
                }
                printf("\x1b[32mBackground character toggled to '%c'.\x1b[0m\n", current_bg);
                break;
        }
        printf("\nPress Enter to continue...");
        char dummy[100];
        fgets(dummy, sizeof(dummy), stdin);
    }
    return 0;
}
