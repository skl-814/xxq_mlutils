
typedef enum {
    UI_EVENT_MOUSE_ENTER,
    UI_EVENT_MOUSE_LEAVE,
    UI_EVENT_MOUSE_PRESS,
    UI_EVENT_MOUSE_CLICK
} UiEventType;

typedef struct {
    UiEventType type;
    int mouse_x, mouse_y
} UiEvent;

typedef struct Widget Widget;

typedef struct {
    void (*preferred_size)(Widget* w, int* w_out, int* h_out);
    void (*layout)(Widget* w, int x, int y, int width, int height);
    void (*render)(Widget* w);
    void (*handle_event)(Widget* w, UiEvent event);
    void (*destory)(Widget* w);
} WidgehVtable;

struct Widget {
    WidgehVtable vtable;
    int x,y,w,h;
    int visible;
};