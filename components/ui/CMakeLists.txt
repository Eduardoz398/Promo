idf_component_register(SRCS "ui.c"
                            "ui_keyboard.c"
                            "ui_settings.c"
                            "ui_time.c"
                            "ui_render.c"
                            "ui_widgets.c"
                            "ui_study_render.c"
                            "ui_settings_render.c" INCLUDE_DIRS
                            "include" REQUIRES study storage graphics battery)
