ifeq ($(BR2_PACKAGE_RKNN_FACE), y)
    RKNN_FACE_VERSION:=1.0.0
    RKNN_FACE_SITE=$(TOPDIR)/../external/rknn_face
    RKNN_FACE_SITE_METHOD=local
    RKNN_FACE_INSTALL_STAGING = YES
    RKNN_FACE_DEPENDENCIES = rockchip-rga sqlite alsa-lib rockchip-mpp jpeg jpeg-turbo opencv4 libcurl json-for-modern-cpp
    RKNN_FACE_CONF_OPTS += "-DOpenCV_DIR=$(TARGET_DIR)/usr/lib/cmake/opencv4"

define RKNN_FACE_PRE_BUILD_HOOKS
    mkdir -p $(STAGING_DIR)/usr/include/rknn
    $(INSTALL) -D -m 0644 $(@D)/3rdparty/librknn_api_1.4.0/include/* $(STAGING_DIR)/usr/include/rknn/
    cp -r $(@D)/3rdparty/librknn_api_1.4.0/lib/* $(STAGING_DIR)/usr/lib/
    cp -r $(@D)/3rdparty/librknn_api_1.4.0/lib/* $(TARGET_DIR)/usr/lib/

    cp -r $(@D)/3rdparty/rga_1.3.1/lib/* $(TARGET_DIR)/usr/lib/
endef

RKNN_FACE_PRE_CONFIGURE_HOOKS += RKNN_FACE_PRE_BUILD_HOOKS

$(eval $(cmake-package))
endif
