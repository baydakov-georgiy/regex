#include <iostream>
#include <string> 
#include <cassert>

typedef enum {
    Locked,
    Unlocked
} State;

std::string state_as_str(State state)
{
    switch (state) {
    case Locked:
        return "Locked";
    case Unlocked:
        return "Unlocked";
    default:
        assert(0 && "state_as_str: Illegaly state");
    }
}

#define STATE_COUNT 2

typedef enum {
    Push,
    Coin
} Event;

#define EVENT_COUNT 2

State FSM[STATE_COUNT][EVENT_COUNT] = {
    {Locked, Unlocked},
    {Locked, Unlocked}
};

State next_state(State state, Event event)
{
    assert(state < STATE_COUNT && event < EVENT_COUNT);
    return FSM[state][event];
}

int main() {
    State state = Locked;
    while (true) {
        // Input event
        std::cout << "State: " << state_as_str(state) << std::endl;
        std::string word;
        std::cout << "> ";
        std::cin >> word;

        // Event Handler
        if (word == "push")
            state = next_state(state, Push);
        else if (word == "coin")
            state = next_state(state, Coin);
        else if (word == "quit")
            return 0;
        else
        {
            std::cout << "Error: Illegaly  event" << std::endl;
            continue;
        }
    }

    return 0;
}
