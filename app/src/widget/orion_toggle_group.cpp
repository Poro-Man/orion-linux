#include "widget/orion_toggle_group.h"

namespace {
const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);
}

// ===========================================================================
// OrionToggle
// ===========================================================================

struct _OrionToggle
{
    GObject parent;
    char* label;
    char* icon_name;
    char* name;
    char* tooltip;
    GtkWidget* child;       // owned (ref_sink) until placed in the button
    gboolean use_underline;
    gboolean enabled;

    OrionToggleGroup* group;  // not owned
    GtkWidget* button;        // owned by the group's widget tree
    guint index;
};

G_DEFINE_FINAL_TYPE(OrionToggle, orion_toggle, G_TYPE_OBJECT)

enum {
    T_PROP_0, T_PROP_LABEL, T_PROP_USE_UNDERLINE, T_PROP_ICON_NAME, T_PROP_CHILD,
    T_PROP_NAME, T_PROP_TOOLTIP, T_PROP_ENABLED, T_PROP_INDEX, T_N_PROPS
};
static GParamSpec* t_props[T_N_PROPS];

static void
toggle_update_button(OrionToggle* self)
{
    if (!self->button) return;
    GtkButton* button = GTK_BUTTON(self->button);
    GtkWidget* content = NULL;
    if (self->child) {
        content = self->child;
    } else if (self->icon_name && *self->icon_name && self->label && *self->label) {
        content = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_widget_set_halign(content, GTK_ALIGN_CENTER);
        gtk_box_append(GTK_BOX(content), gtk_image_new_from_icon_name(self->icon_name));
        GtkWidget* label = self->use_underline ? gtk_label_new_with_mnemonic(self->label) : gtk_label_new(self->label);
        gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_END);
        gtk_box_append(GTK_BOX(content), label);
    } else if (self->icon_name && *self->icon_name) {
        content = gtk_image_new_from_icon_name(self->icon_name);
    } else {
        content = self->use_underline ? gtk_label_new_with_mnemonic(self->label ? self->label : "")
                                      : gtk_label_new(self->label ? self->label : "");
        gtk_label_set_ellipsize(GTK_LABEL(content), PANGO_ELLIPSIZE_END);
    }
    if (gtk_button_get_child(button) != content) {
        // The custom child is kept alive across button rebuilds by our ref.
        gtk_button_set_child(button, content);
    }
    gtk_widget_set_tooltip_markup(self->button, self->tooltip);
    gtk_widget_set_sensitive(self->button, self->enabled);
    // Accessible name for icon-only toggles.
    if (self->label && *self->label) {
        gtk_accessible_update_property(GTK_ACCESSIBLE(self->button), GTK_ACCESSIBLE_PROPERTY_LABEL, self->label, -1);
    } else if (self->tooltip && *self->tooltip) {
        gtk_accessible_update_property(GTK_ACCESSIBLE(self->button), GTK_ACCESSIBLE_PROPERTY_LABEL, self->tooltip, -1);
    }
}

static void
set_string(char** slot, const char* value)
{
    g_free(*slot);
    *slot = g_strdup(value);
}

static void
orion_toggle_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionToggle* self = ORION_TOGGLE(object);
    switch (id) {
        case T_PROP_LABEL: g_value_set_string(value, self->label); break;
        case T_PROP_USE_UNDERLINE: g_value_set_boolean(value, self->use_underline); break;
        case T_PROP_ICON_NAME: g_value_set_string(value, self->icon_name); break;
        case T_PROP_CHILD: g_value_set_object(value, self->child); break;
        case T_PROP_NAME: g_value_set_string(value, self->name); break;
        case T_PROP_TOOLTIP: g_value_set_string(value, self->tooltip); break;
        case T_PROP_ENABLED: g_value_set_boolean(value, self->enabled); break;
        case T_PROP_INDEX: g_value_set_uint(value, self->index); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_toggle_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionToggle* self = ORION_TOGGLE(object);
    switch (id) {
        case T_PROP_LABEL: orion_toggle_set_label(self, g_value_get_string(value)); break;
        case T_PROP_USE_UNDERLINE:
            self->use_underline = g_value_get_boolean(value);
            toggle_update_button(self);
            g_object_notify_by_pspec(object, pspec);
            break;
        case T_PROP_ICON_NAME: orion_toggle_set_icon_name(self, g_value_get_string(value)); break;
        case T_PROP_CHILD: orion_toggle_set_child(self, GTK_WIDGET(g_value_get_object(value))); break;
        case T_PROP_NAME: orion_toggle_set_name(self, g_value_get_string(value)); break;
        case T_PROP_TOOLTIP:
            set_string(&self->tooltip, g_value_get_string(value));
            toggle_update_button(self);
            g_object_notify_by_pspec(object, pspec);
            break;
        case T_PROP_ENABLED:
            self->enabled = g_value_get_boolean(value);
            toggle_update_button(self);
            g_object_notify_by_pspec(object, pspec);
            break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_toggle_dispose(GObject* object)
{
    g_clear_object(&ORION_TOGGLE(object)->child);
    G_OBJECT_CLASS(orion_toggle_parent_class)->dispose(object);
}

static void
orion_toggle_finalize(GObject* object)
{
    OrionToggle* self = ORION_TOGGLE(object);
    g_free(self->label);
    g_free(self->icon_name);
    g_free(self->name);
    g_free(self->tooltip);
    G_OBJECT_CLASS(orion_toggle_parent_class)->finalize(object);
}

static void
orion_toggle_class_init(OrionToggleClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    object_class->get_property = orion_toggle_get_property;
    object_class->set_property = orion_toggle_set_property;
    object_class->dispose = orion_toggle_dispose;
    object_class->finalize = orion_toggle_finalize;

    t_props[T_PROP_LABEL] = g_param_spec_string("label", NULL, NULL, NULL, rw);
    t_props[T_PROP_USE_UNDERLINE] = g_param_spec_boolean("use-underline", NULL, NULL, FALSE, rw);
    t_props[T_PROP_ICON_NAME] = g_param_spec_string("icon-name", NULL, NULL, NULL, rw);
    t_props[T_PROP_CHILD] = g_param_spec_object("child", NULL, NULL, GTK_TYPE_WIDGET, rw);
    t_props[T_PROP_NAME] = g_param_spec_string("name", NULL, NULL, NULL, rw);
    t_props[T_PROP_TOOLTIP] = g_param_spec_string("tooltip", NULL, NULL, NULL, rw);
    t_props[T_PROP_ENABLED] = g_param_spec_boolean("enabled", NULL, NULL, TRUE, rw);
    t_props[T_PROP_INDEX] = g_param_spec_uint("index", NULL, NULL, 0, G_MAXUINT, GTK_INVALID_LIST_POSITION,
        (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_properties(object_class, T_N_PROPS, t_props);
}

static void
orion_toggle_init(OrionToggle* self)
{
    self->enabled = TRUE;
    self->index = GTK_INVALID_LIST_POSITION;
}

OrionToggle*
orion_toggle_new(void)
{
    return ORION_TOGGLE(g_object_new(ORION_TYPE_TOGGLE, NULL));
}

const char*
orion_toggle_get_label(OrionToggle* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE(self), NULL);
    return self->label;
}

void
orion_toggle_set_label(OrionToggle* self, const char* label)
{
    g_return_if_fail(ORION_IS_TOGGLE(self));
    if (g_strcmp0(self->label, label) == 0) return;
    set_string(&self->label, label);
    toggle_update_button(self);
    g_object_notify_by_pspec(G_OBJECT(self), t_props[T_PROP_LABEL]);
}

const char*
orion_toggle_get_icon_name(OrionToggle* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE(self), NULL);
    return self->icon_name;
}

void
orion_toggle_set_icon_name(OrionToggle* self, const char* icon_name)
{
    g_return_if_fail(ORION_IS_TOGGLE(self));
    if (g_strcmp0(self->icon_name, icon_name) == 0) return;
    set_string(&self->icon_name, icon_name);
    toggle_update_button(self);
    g_object_notify_by_pspec(G_OBJECT(self), t_props[T_PROP_ICON_NAME]);
}

GtkWidget*
orion_toggle_get_child(OrionToggle* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE(self), NULL);
    return self->child;
}

void
orion_toggle_set_child(OrionToggle* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_TOGGLE(self));
    if (self->child == child) return;
    if (child) g_object_ref_sink(child);
    if (self->button && self->child && gtk_button_get_child(GTK_BUTTON(self->button)) == self->child) {
        gtk_button_set_child(GTK_BUTTON(self->button), NULL);
    }
    g_clear_object(&self->child);
    self->child = child;
    toggle_update_button(self);
    g_object_notify_by_pspec(G_OBJECT(self), t_props[T_PROP_CHILD]);
}

const char*
orion_toggle_get_name(OrionToggle* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE(self), NULL);
    return self->name;
}

void
orion_toggle_set_name(OrionToggle* self, const char* name)
{
    g_return_if_fail(ORION_IS_TOGGLE(self));
    if (g_strcmp0(self->name, name) == 0) return;
    set_string(&self->name, name);
    g_object_notify_by_pspec(G_OBJECT(self), t_props[T_PROP_NAME]);
}

guint
orion_toggle_get_index(OrionToggle* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE(self), GTK_INVALID_LIST_POSITION);
    return self->index;
}

// ===========================================================================
// OrionToggleGroup
// ===========================================================================

struct _OrionToggleGroup
{
    GtkWidget parent;
    GtkWidget* box;
    GPtrArray* toggles;  // OrionToggle*, owned
    guint active;
    gboolean can_shrink;
    gboolean updating;
};

static void orion_toggle_group_buildable_init(GtkBuildableIface* iface);
static GtkBuildableIface* group_parent_buildable;

G_DEFINE_FINAL_TYPE_WITH_CODE(OrionToggleGroup, orion_toggle_group, GTK_TYPE_WIDGET,
    G_IMPLEMENT_INTERFACE(GTK_TYPE_BUILDABLE, orion_toggle_group_buildable_init))

enum {
    G_PROP_0, G_PROP_ACTIVE, G_PROP_ACTIVE_NAME, G_PROP_HOMOGENEOUS, G_PROP_CAN_SHRINK,
    G_PROP_N_TOGGLES, G_N_PROPS
};
static GParamSpec* g_props[G_N_PROPS];

static void
group_sync_buttons(OrionToggleGroup* self)
{
    self->updating = TRUE;
    for (guint i = 0; i < self->toggles->len; i++) {
        OrionToggle* t = ORION_TOGGLE(g_ptr_array_index(self->toggles, i));
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(t->button), i == self->active);
    }
    self->updating = FALSE;
}

static void
group_reindex(OrionToggleGroup* self)
{
    for (guint i = 0; i < self->toggles->len; i++) {
        OrionToggle* t = ORION_TOGGLE(g_ptr_array_index(self->toggles, i));
        if (t->index != i) {
            t->index = i;
            g_object_notify_by_pspec(G_OBJECT(t), t_props[T_PROP_INDEX]);
        }
    }
}

static void
on_button_toggled(GtkToggleButton* button, gpointer user_data)
{
    OrionToggle* toggle = ORION_TOGGLE(user_data);
    OrionToggleGroup* self = toggle->group;
    if (!self || self->updating) return;
    if (gtk_toggle_button_get_active(button)) {
        orion_toggle_group_set_active(self, toggle->index);
    } else if (toggle->index == self->active) {
        // Clicking the active toggle keeps it active.
        group_sync_buttons(self);
    }
}

static void
orion_toggle_group_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionToggleGroup* self = ORION_TOGGLE_GROUP(object);
    switch (id) {
        case G_PROP_ACTIVE: g_value_set_uint(value, self->active); break;
        case G_PROP_ACTIVE_NAME: g_value_set_string(value, orion_toggle_group_get_active_name(self)); break;
        case G_PROP_HOMOGENEOUS: g_value_set_boolean(value, gtk_box_get_homogeneous(GTK_BOX(self->box))); break;
        case G_PROP_CAN_SHRINK: g_value_set_boolean(value, self->can_shrink); break;
        case G_PROP_N_TOGGLES: g_value_set_uint(value, self->toggles->len); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_toggle_group_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionToggleGroup* self = ORION_TOGGLE_GROUP(object);
    switch (id) {
        case G_PROP_ACTIVE: orion_toggle_group_set_active(self, g_value_get_uint(value)); break;
        case G_PROP_ACTIVE_NAME: orion_toggle_group_set_active_name(self, g_value_get_string(value)); break;
        case G_PROP_HOMOGENEOUS:
            gtk_box_set_homogeneous(GTK_BOX(self->box), g_value_get_boolean(value));
            g_object_notify_by_pspec(object, pspec);
            break;
        case G_PROP_CAN_SHRINK:
            self->can_shrink = g_value_get_boolean(value);
            g_object_notify_by_pspec(object, pspec);
            break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_toggle_group_dispose(GObject* object)
{
    OrionToggleGroup* self = ORION_TOGGLE_GROUP(object);
    if (self->toggles) {
        for (guint i = 0; i < self->toggles->len; i++) {
            OrionToggle* t = ORION_TOGGLE(g_ptr_array_index(self->toggles, i));
            t->group = NULL;
            t->button = NULL;
        }
        g_clear_pointer(&self->toggles, g_ptr_array_unref);
    }
    g_clear_pointer(&self->box, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_toggle_group_parent_class)->dispose(object);
}

static void
orion_toggle_group_class_init(OrionToggleGroupClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_toggle_group_get_property;
    object_class->set_property = orion_toggle_group_set_property;
    object_class->dispose = orion_toggle_group_dispose;

    g_props[G_PROP_ACTIVE] = g_param_spec_uint("active", NULL, NULL, 0, G_MAXUINT, GTK_INVALID_LIST_POSITION, rw);
    g_props[G_PROP_ACTIVE_NAME] = g_param_spec_string("active-name", NULL, NULL, NULL, rw);
    g_props[G_PROP_HOMOGENEOUS] = g_param_spec_boolean("homogeneous", NULL, NULL, FALSE, rw);
    g_props[G_PROP_CAN_SHRINK] = g_param_spec_boolean("can-shrink", NULL, NULL, TRUE, rw);
    g_props[G_PROP_N_TOGGLES] = g_param_spec_uint("n-toggles", NULL, NULL, 0, G_MAXUINT, 0,
        (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_properties(object_class, G_N_PROPS, g_props);

    gtk_widget_class_set_layout_manager_type(widget_class, GTK_TYPE_BIN_LAYOUT);
    gtk_widget_class_set_css_name(widget_class, "toggle-group");
    gtk_widget_class_set_accessible_role(widget_class, GTK_ACCESSIBLE_ROLE_GROUP);
}

static void
orion_toggle_group_init(OrionToggleGroup* self)
{
    self->toggles = g_ptr_array_new_with_free_func(g_object_unref);
    self->active = GTK_INVALID_LIST_POSITION;
    self->can_shrink = TRUE;
    self->box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(self->box, "linked");
    gtk_widget_set_parent(self->box, GTK_WIDGET(self));
}

static void
orion_toggle_group_buildable_add_child(GtkBuildable* buildable, GtkBuilder* builder, GObject* child, const char* type)
{
    if (ORION_IS_TOGGLE(child)) {
        orion_toggle_group_add(ORION_TOGGLE_GROUP(buildable), ORION_TOGGLE(child));
    } else {
        group_parent_buildable->add_child(buildable, builder, child, type);
    }
}

static void
orion_toggle_group_buildable_init(GtkBuildableIface* iface)
{
    group_parent_buildable = (GtkBuildableIface*)g_type_interface_peek_parent(iface);
    iface->add_child = orion_toggle_group_buildable_add_child;
}

GtkWidget*
orion_toggle_group_new(void)
{
    return GTK_WIDGET(g_object_new(ORION_TYPE_TOGGLE_GROUP, NULL));
}

void
orion_toggle_group_add(OrionToggleGroup* self, OrionToggle* toggle)
{
    g_return_if_fail(ORION_IS_TOGGLE_GROUP(self));
    g_return_if_fail(ORION_IS_TOGGLE(toggle));
    g_return_if_fail(toggle->group == NULL);

    g_ptr_array_add(self->toggles, g_object_ref(toggle));
    toggle->group = self;
    toggle->index = self->toggles->len - 1;

    toggle->button = gtk_toggle_button_new();
    gtk_widget_set_hexpand(toggle->button, TRUE);
    gtk_widget_add_css_class(toggle->button, "toggle");
    g_signal_connect_object(toggle->button, "toggled", G_CALLBACK(on_button_toggled), toggle, (GConnectFlags)0);
    gtk_box_append(GTK_BOX(self->box), toggle->button);
    toggle_update_button(toggle);
    g_object_notify_by_pspec(G_OBJECT(toggle), t_props[T_PROP_INDEX]);

    g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_N_TOGGLES]);
    if (self->active == GTK_INVALID_LIST_POSITION) {
        orion_toggle_group_set_active(self, toggle->index);
    } else {
        group_sync_buttons(self);
    }
}

void
orion_toggle_group_remove(OrionToggleGroup* self, OrionToggle* toggle)
{
    g_return_if_fail(ORION_IS_TOGGLE_GROUP(self));
    g_return_if_fail(ORION_IS_TOGGLE(toggle) && toggle->group == self);

    guint index = toggle->index;
    gtk_box_remove(GTK_BOX(self->box), toggle->button);
    toggle->button = NULL;
    toggle->group = NULL;
    toggle->index = GTK_INVALID_LIST_POSITION;
    g_ptr_array_remove_index(self->toggles, index);  // drops our ref
    group_reindex(self);
    g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_N_TOGGLES]);

    if (self->active == index) {
        self->active = GTK_INVALID_LIST_POSITION;
        g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_ACTIVE]);
        g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_ACTIVE_NAME]);
    } else if (self->active != GTK_INVALID_LIST_POSITION && self->active > index) {
        self->active--;
        g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_ACTIVE]);
    }
    group_sync_buttons(self);
}

void
orion_toggle_group_remove_all(OrionToggleGroup* self)
{
    g_return_if_fail(ORION_IS_TOGGLE_GROUP(self));
    while (self->toggles->len) {
        orion_toggle_group_remove(self, ORION_TOGGLE(g_ptr_array_index(self->toggles, self->toggles->len - 1)));
    }
}

OrionToggle*
orion_toggle_group_get_toggle(OrionToggleGroup* self, guint index)
{
    g_return_val_if_fail(ORION_IS_TOGGLE_GROUP(self), NULL);
    if (index >= self->toggles->len) return NULL;
    return ORION_TOGGLE(g_ptr_array_index(self->toggles, index));
}

OrionToggle*
orion_toggle_group_get_toggle_by_name(OrionToggleGroup* self, const char* name)
{
    g_return_val_if_fail(ORION_IS_TOGGLE_GROUP(self), NULL);
    for (guint i = 0; name && i < self->toggles->len; i++) {
        OrionToggle* t = ORION_TOGGLE(g_ptr_array_index(self->toggles, i));
        if (g_strcmp0(t->name, name) == 0) return t;
    }
    return NULL;
}

guint
orion_toggle_group_get_n_toggles(OrionToggleGroup* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE_GROUP(self), 0);
    return self->toggles->len;
}

guint
orion_toggle_group_get_active(OrionToggleGroup* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE_GROUP(self), GTK_INVALID_LIST_POSITION);
    return self->active;
}

void
orion_toggle_group_set_active(OrionToggleGroup* self, guint index)
{
    g_return_if_fail(ORION_IS_TOGGLE_GROUP(self));
    if (index >= self->toggles->len) index = GTK_INVALID_LIST_POSITION;
    if (self->active == index) {
        group_sync_buttons(self);
        return;
    }
    self->active = index;
    group_sync_buttons(self);
    g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_ACTIVE]);
    g_object_notify_by_pspec(G_OBJECT(self), g_props[G_PROP_ACTIVE_NAME]);
}

const char*
orion_toggle_group_get_active_name(OrionToggleGroup* self)
{
    g_return_val_if_fail(ORION_IS_TOGGLE_GROUP(self), NULL);
    OrionToggle* t = orion_toggle_group_get_toggle(self, self->active);
    return t ? t->name : NULL;
}

void
orion_toggle_group_set_active_name(OrionToggleGroup* self, const char* name)
{
    g_return_if_fail(ORION_IS_TOGGLE_GROUP(self));
    OrionToggle* t = orion_toggle_group_get_toggle_by_name(self, name);
    orion_toggle_group_set_active(self, t ? t->index : GTK_INVALID_LIST_POSITION);
}
