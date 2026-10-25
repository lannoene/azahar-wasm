#pragma once

#include "core/frontend/applets/swkbd.h"


class SDL_Keyboard final : public Frontend::SoftwareKeyboard {
public:
    explicit SDL_Keyboard();
    void Execute(const Frontend::KeyboardConfig& config) override;
    void ShowError(const std::string& error) override;
private:
    u8 ok_id;
    std::string input_text;
    static constexpr u8 forgot_id = 1;
    static constexpr u8 cancel_id = 0;
};