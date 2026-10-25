#include "swkbd.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <SDL2/SDL.h>

SDL_Keyboard::SDL_Keyboard() {}

// opens input
void SDL_Keyboard::Execute(const Frontend::KeyboardConfig& config) {
    SoftwareKeyboard::Execute(config);
    if (this->config.button_config != Frontend::ButtonConfig::None) {
        ok_id = static_cast<u8>(this->config.button_config);
    }
#ifdef __EMSCRIPTEN__
    auto out = MAIN_THREAD_EM_ASM_PTR({
        let result = window.prompt("HLE swkbd:");
        if (result === null) {
            // cancelled
            return 0;
        }
        return stringToNewUTF8(result);
    });
    u8 input_button = ok_id;
    if (out) {
        input_text = reinterpret_cast<const char*>(out);
        free(out);
        input_button = cancel_id;
    }
    Finalize(input_text, input_button);
#else
    DefaultKeyboard::Execute(config);
#endif
}

void SDL_Keyboard::ShowError(const std::string& error) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "HLE swkbd Error", error.c_str(), nullptr);
}