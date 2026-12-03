#ifndef META_WINDOW_RULES_H
#define META_WINDOW_RULES_H

#include "window-private.h"

MetaMenuOp meta_window_rules_menu (MetaWindow *window, MetaMenuOp *insensitive);
void meta_window_rules_load (MetaWindow *window);
void meta_window_rules_apply_geometry (MetaWindow *window, MetaRectangle *rect);
void meta_window_rules_set_sticky (MetaWindow *window);
void meta_window_rules_open_config (void);
void meta_window_rules_save (MetaWindow *window);
void meta_window_rules_toggle (MetaWindow *window, MetaMenuOp op);

#endif
