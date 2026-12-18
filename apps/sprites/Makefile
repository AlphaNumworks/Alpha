apps += Sprites::App
app_headers += apps/sprites/app.h

SFLAGS += -DHAS_SPRITE

app_sprites_src = $(addprefix apps/sprites/,\
	app.cpp \
	\
	sprite/sprite.cpp \
	\
	controllers/menu_controller.cpp \
	controllers/sprite_parameter_controller.cpp \
	controllers/sprite_editor_controller.cpp \
	controllers/cells/sprite_name_cell.cpp \
	\
	store/sprite_store.cpp \
	\
	views/CanvaView.cpp \
	views/shape/Rect.cpp \
)

apps_src += $(app_sprites_src)

i18n_files += $(call i18n_with_universal_for,sprites/i18n/base)

$(eval $(call depends_on_image,apps/sprites/app.cpp,apps/sprites/sprites_icon.png))
