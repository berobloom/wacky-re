# SDL loads the X11 libraries when it starts, but to know their names its build looks for libX11.so and the
# others, which are in the -dev packages. The 64-bit ones of those have the same headers. So with the headers
# there and the 32-bit libraries installed, as they are on a computer that runs 32-bit games, the names
# are enough: this makes them in the build folder, and libx11-dev:i386 and the rest aren't needed.
set(LIB32 ${CMAKE_CURRENT_BINARY_DIR}/lib32)
foreach(name X11 Xext Xcursor Xi Xfixes Xrandr Xss)
    file(GLOB named /usr/lib/i386-linux-gnu/lib${name}.so /usr/lib32/lib${name}.so /usr/lib/lib${name}.so)
    file(GLOB numbered /usr/lib/i386-linux-gnu/lib${name}.so.? /usr/lib32/lib${name}.so.?)
    if(numbered AND NOT named)
        list(GET numbered 0 library)
        file(MAKE_DIRECTORY ${LIB32})
        file(CREATE_LINK ${library} ${LIB32}/lib${name}.so SYMBOLIC)
    endif()
endforeach()
if(EXISTS ${LIB32})
    list(APPEND CMAKE_LIBRARY_PATH ${LIB32})
endif()
