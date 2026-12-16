#include "menu.h"
#include "memory_info.h"
#include <iostream>

static void displayMenuOptions()
{
    std::cout << "\n========= Virtual Memory Manager =========\n";
    std::cout << "1. Show System Information\n";
    std::cout << "2. Scan Virtual Address Space Regions\n";
    std::cout << "3. Allocate Memory (Two-Stage)\n";
    std::cout << "4. Change Memory Page Protection\n";
    std::cout << "0. Exit\n";
    std::cout << "==========================================\n";
    std::cout << "Select an option: ";
}

void runMenu()
{
    int option = -1;

    while (option != 0)
    {
        displayMenuOptions();

        if (!(std::cin >> option))
        {
            std::cout << "Invalid input. Please enter a number.\n";
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            option = -1;
            continue;
        }

        switch (option)
        {
        case 1:
            printSystemInfo();
            break;
        case 2:
            scanVirtualAddressSpace();
            break;
        case 3:
            allocateMemoryTwoStage();
            break;
        case 4:
            changeMemoryProtection();
            break;
        case 0:
            std::cout << "Exiting program.\n";
            break;
        default:
            std::cout << "Unknown option. Try again.\n";
            break;
        }
    }
}