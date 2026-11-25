# Opções de compilação comuns a todos os alvos do 4clip.
function(fourclip_set_compiler_options target)
    if(MSVC)
        # /utf-8: acentos em literais. /permissive-: C++ padrão estrito.
        target_compile_options(${target} PRIVATE /W4 /utf-8 /permissive-)
        # windows.h sem as macros min/max (quebram std::min e std::numeric_limits::max).
        target_compile_definitions(${target} PRIVATE NOMINMAX)
        if(FOURCLIP_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic
            -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual
        )
        if(FOURCLIP_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()

    # Proíbe conversão implícita de const char* para QString (fonte de bugs de
    # acentuação) e APIs do Qt marcadas como obsoletas até a 6.5.
    target_compile_definitions(${target} PRIVATE
        QT_NO_CAST_FROM_ASCII
        QT_NO_CAST_TO_ASCII
        QT_NO_URL_CAST_FROM_STRING
        QT_DISABLE_DEPRECATED_UP_TO=0x060500
    )
endfunction()
