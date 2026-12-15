// Test wirtualnego kontrolera: tworzy wirtualnego Xboxa 360 i co sekundę
// wciska oraz puszcza R3 (klik prawego drążka). Podgląd: gamepad-tester.com.

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "integration/VirtualControllerOutput.hpp"

using namespace remapper;
using namespace std::chrono_literals;

int main() {
    VirtualControllerOutput pad;
    std::string error;
    if (!pad.Initialize(error)) {
        std::cerr << "Błąd: " << error << '\n';
        return 1;
    }

    std::cout << "Wirtualny kontroler Xbox 360 utworzony.\n"
        << "Otworz gamepad-tester.com i poszukaj nowego pada.\n"
        << "Przez 20 sekund wirtualny pad bedzie wciskal R3 co sekunde.\n\n";

    std::this_thread::sleep_for(1s);  // chwila, żeby system zarejestrował urządzenie

    ButtonSet pressed;
    pressed.set(IndexOf(Button::RightStickClick));

    for (int i = 0; i < 10; ++i) {
        pad.Submit(pressed);
        std::cout << "R3: wcisniety\n";
        std::this_thread::sleep_for(1s);

        pad.Submit(ButtonSet{});
        std::cout << "R3: puszczony\n";
        std::this_thread::sleep_for(1s);
    }

    std::cout << "\nKoniec testu.\n";
    return 0;
}