# What the Linux version is built in: an Ubuntu that is old enough for its glibc, with a newer GTK
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive \
    PATH=/opt/gtk/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin \
    PKG_CONFIG_PATH=/opt/gtk/lib/pkgconfig:/opt/gtk/share/pkgconfig

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential bison ca-certificates curl desktop-file-utils flex gettext git gperf patchelf pkg-config \
        python3-packaging python3-pip squashfs-tools xz-utils \
        libdrm-dev libepoxy-dev libexpat1-dev libffi-dev libfribidi-dev libgdk-pixbuf-2.0-dev libgles2 libgraphene-1.0-dev \
        libjpeg-dev libpcre2-dev libpixman-1-dev libpng-dev libtiff-dev libxkbcommon-dev zlib1g-dev \
        libx11-dev libxcursor-dev libxdamage-dev libxext-dev libxfixes-dev libxi-dev libxinerama-dev libxrandr-dev \
        libxrender-dev \
    && rm -rf /var/lib/apt/lists/* \
    && echo /opt/gtk/lib > /etc/ld.so.conf.d/000-gtk.conf

RUN pip3 install --no-cache-dir cmake==3.31.6 meson==1.11.1 ninja==1.13.0

COPY lib.sh /usr/local/bin/lib.sh
ARG JOBS=

RUN lib.sh https://download.gnome.org/sources/glib/2.88/glib-2.88.4.tar.xz \
    25fd169f3b2f91fe2391ad297883ce0fcf30c69fc789ffd1c9672d1332b1c5a8 \
    -Ddtrace=disabled -Dglib_debug=disabled -Dintrospection=disabled -Dlibelf=disabled -Dlibmount=disabled \
    -Dman-pages=disabled -Dnls=disabled -Dselinux=disabled -Dsysprof=disabled -Dsystemtap=disabled -Dtests=false

RUN lib.sh https://gitlab.freedesktop.org/-/project/121/uploads/5f5d2e19a230e8b8250d9a7c2f280846/wayland-1.26.0.tar.xz \
    64176eaa46e4969903e286f8e5ef8331affc17fdf03ac9b58381d2b23162b7a3 \
    -Ddocumentation=false -Ddtd_validation=false -Dtests=false

RUN lib.sh https://gitlab.freedesktop.org/-/project/2891/uploads/b09ec29f7a671bffbfa8896065864a04/wayland-protocols-1.50.tar.xz \
    4460c20cfcf68b994a5ee206ed15fc19ad312f16c96075186e83b0e3f4aa48a5 \
    -Dtests=false

RUN lib.sh https://download.savannah.gnu.org/releases/freetype/freetype-2.14.3.tar.xz \
    36bc4f1cc413335368ee656c42afca65c5a3987e8768cc28cf11ba775e785a5f \
    -Dbrotli=disabled -Dbzip2=disabled -Dharfbuzz=disabled

# with the configuration and the fonts of the system it runs on
RUN lib.sh https://gitlab.freedesktop.org/api/v4/projects/890/packages/generic/fontconfig/2.18.4/fontconfig-2.18.4.tar.xz \
    95013637eff5f81d4871dd16cd098c273264c16d0f9f0b27cc43b81b2794bee3 \
    --sysconfdir=/etc --localstatedir=/var -Dcache-build=disabled -Ddoc=disabled -Dnls=disabled -Dtests=disabled \
    -Dtools=disabled

RUN lib.sh https://github.com/harfbuzz/harfbuzz/releases/download/14.6.0/harfbuzz-14.6.0.tar.xz \
    d07a007327277708a2a73ae437887cdbaf282937f6d03ca5467723e9099af586 \
    -Dcairo=disabled -Dchafa=disabled -Ddocs=disabled -Dfreetype=enabled -Dglib=enabled -Dgobject=disabled \
    -Dgpu=disabled -Dicu=disabled -Dintrospection=disabled -Dtests=disabled -Dutilities=disabled

RUN lib.sh https://cairographics.org/releases/cairo-1.18.6.tar.xz \
    1c767308174337a74694da0f3ec069c271452163a1ef4540964c50c301f157d4 \
    -Dfontconfig=enabled -Dfreetype=enabled -Dglib=enabled -Dlzo=disabled -Dspectre=disabled -Dsymbol-lookup=disabled \
    -Dtests=disabled -Dxlib=enabled

RUN lib.sh https://download.gnome.org/sources/pango/1.57/pango-1.57.1.tar.xz \
    e65d6d117080dc3aeeb7d8b4b3b518f7383aa2e6cfce23117c623cd624764c2f \
    -Dbuild-examples=false -Dbuild-testsuite=false -Dfontconfig=enabled -Dfreetype=enabled -Dintrospection=disabled \
    -Dlibthai=disabled -Dxft=disabled

RUN lib.sh https://download.gnome.org/sources/gtk/4.22/gtk-4.22.5.tar.xz \
    7fd725deb2cb3f8dc218ad862c5056ff8548f49d3b0e4081796e444c22d19686 \
    -Dbuild-demos=false -Dbuild-examples=false -Dbuild-tests=false -Dbuild-testsuite=false -Dintrospection=disabled \
    -Dmedia-gstreamer=disabled -Dprint-cups=disabled -Dvulkan=disabled

# the start of an AppImage
RUN mkdir /opt/appimage && cd /opt/appimage \
    && curl -fsSL --retry 3 -o runtime https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64 \
    && echo "2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d  runtime" | sha256sum -c --quiet
