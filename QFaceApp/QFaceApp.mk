################################################################################
#
# QFaceApp
#
################################################################################

QFACEAPP_VERSION = 1.0.0
QFACEAPP_SITE = $(TOPDIR)/../app/rknn_face_qt_app
QFACEAPP_SITE_METHOD = local

QFACEAPP_DEPENDENCIES = rknn_face qt5base

ifeq ($(BR2_PACKAGE_QT5BASE_EGLFS), y)
	QFACEAPP_CONFIGURE_OPTS += QMAKE_CXXFLAGS+=-DQT_EGLFS
else
	ifeq ($(BR2_PACKAGE_QT5BASE_LINUXFB_RGB565),y)
		QFACEAPP_CONFIGURE_OPTS += QMAKE_CXXFLAGS+=-DQT_FB_DRM_RGB565
	else ifeq ($(BR2_PACKAGE_QT5BASE_LINUXFB_RGB32),y)
		QFACEAPP_CONFIGURE_OPTS += QMAKE_CXXFLAGS+=-DQT_FB_DRM_RGB32
	else ifeq ($(BR2_PACKAGE_QT5BASE_LINUXFB_ARGB32),y)
		QFACEAPP_CONFIGURE_OPTS += QMAKE_CXXFLAGS+=-DQT_FB_DRM_ARGB32
	endif
endif

define QFACEAPP_CONFIGURE_CMDS
	cd $(@D); $(TARGET_MAKE_ENV) $(HOST_DIR)/bin/qmake $(QFACEAPP_CONFIGURE_OPTS)
endef

define QFACEAPP_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) -C $(@D)
endef

define QFACEAPP_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/qface	$(TARGET_DIR)/usr/bin/qface
	$(INSTALL) -D -m 0755 $(@D)/S51QFaceApp $(TARGET_DIR)/etc/init.d/
endef

$(eval $(generic-package))
