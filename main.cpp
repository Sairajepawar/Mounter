#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Check_Browser.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Button.H>
#include <iostream>
#include <cstdio>
#include <memory>
#include <string>
#include <array>
#include <sstream>

// Function to run lsblk and get output
std::string get_lsblk_output() {
    std::string result;
    const char* cmd = "lsblk -o NAME,SIZE,TYPE,MOUNTPOINT -r -n | grep '^sd' | grep part";

    std::array<char, 256> buffer{};
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);

    if (!pipe) {
        return "Failed to run lsblk";
    }
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result.empty() ? "No external drives found." : result;
}

// Callback when "Proceed" button is clicked
void proceed_cb(Fl_Widget* widget, void* data) {
    auto** widgets = static_cast<void**>(data);
    auto* browser = static_cast<Fl_Check_Browser*>(widgets[0]);
    auto* protected_mode = static_cast<Fl_Check_Button*>(widgets[1]);

    std::cout << "\n=== Selected Drives ===\n";
    for (int i = 1; i <= browser->nitems(); i++) {
        if (browser->checked(i)) {
            std::cout << "  - " << browser->text(i) << std::endl;
        }
    }

    std::cout << "Protected Mode: " 
              << (protected_mode->value() ? "ON" : "OFF") 
              << std::endl;
}

// Callback when drives are checked/unchecked
void drive_checked_cb(Fl_Widget* widget, void* data) {
    auto* browser = static_cast<Fl_Check_Browser*>(widget);

    std::cout << "Drive selection changed:\n";
    for (int i = 1; i <= browser->nitems(); i++) {
        if (browser->checked(i)) {
            std::cout << "  - " << browser->text(i) << std::endl;
        }
    }
}

int main(int argc, char** argv) {
    Fl_Window* window = new Fl_Window(600, 500, "External Drive Partitions");

    // Drive list with checkboxes
    Fl_Check_Browser* browser = new Fl_Check_Browser(20, 20, 560, 340);
    browser->textsize(14);
    browser->color(FL_WHITE);

    // Populate drives
    std::string drives = get_lsblk_output();
    std::istringstream iss(drives);
    std::string line;
    while (std::getline(iss, line)) {
        browser->add(line.c_str());
    }
    browser->callback(drive_checked_cb);

    // Protected Mode checkbox
    Fl_Check_Button* protected_mode = new Fl_Check_Button(20, 370, 250, 30, "Open in Protected Mode");
    protected_mode->down_box(FL_DOWN_BOX);

    // Proceed button
    Fl_Button* proceed_btn = new Fl_Button(400, 430, 180, 40, "Proceed");
    proceed_btn->color(fl_rgb_color(0, 120, 215));
    proceed_btn->labelcolor(FL_WHITE);
    proceed_btn->labelfont(FL_BOLD);

    // Pass widgets to callback
    void* widgets[2] = {browser, protected_mode};
    proceed_btn->callback(proceed_cb, widgets);

    window->end();
    window->show(argc, argv);

    return Fl::run();
}
