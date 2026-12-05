include ../configs/config.${ARCH}
OBJS_DIR=../${TEMP}/psdraw3
CXXFLAGS+=${WX_CXXFLAGS} ${GL_CXXFLAGS} -D_USE_DF
LDFLAGS+=${WX_LDFLAGS} ${GL_LDFLAGS}

ifdef WINDOWS
ICON=${OBJS_DIR}/icon.o
else
ICON=
endif

all: ${OBJS_DIR} ../${BIN}/psdraw3${EXT}

include Makefile.common

# macOS nativo: iconos de la barra con SF Symbols (ver ../wxPSeInt/osx_icons.mm)
ifeq ("${ARCH}","mac")
CXXFLAGS+=-DPSEINT_SF_SYMBOLS
OBJS+=${OBJS_DIR}/osx_icons.o
${OBJS_DIR}/osx_icons.o: ../wxPSeInt/osx_icons.mm ../wxPSeInt/osx_icons.h
	${GPP} ${CXXFLAGS} -fobjc-arc -c ../wxPSeInt/osx_icons.mm -o $@
endif

clean:
	${RM} ${OBJS} ../${BIN}/psdraw3${EXT} ${ICON}

../${BIN}/psdraw3${EXT}: ${OBJS} ${ICON}
	${GPP} ${OBJS} ${LDFLAGS} ${ICON} -o $@

${OBJS_DIR}:
	${MKDIR} ${OBJS_DIR}

ifdef WINDOWS
${ICON}: ../wxPSeInt/icon.rc ../bin/imgs/icon.ico
	${WINDRES} -I${WX_DIR}/include -i ../wxPSeInt/icon.rc -o $@
endif
