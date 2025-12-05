#include <iostream>
#include <vector>

using namespace std;

/// <summary>
/// Lift state and movement logic.
/// </summary>
struct LiftController
{
    LiftController() : buttons(vector<bool>(9, false))
    {}

    /// <summary>
    /// Current floor at that the lift is currently is.
    /// Zero-based for compatibility with array indexes.
    /// </summary>
    int current_floor = 0;

    /// <summary>
    /// Target floor to where the lift is moving. Zero-based.
    /// Zero-based for compatibility with array indexes.
    /// </summary>
    int target_floor = 0;

    /// <summary>
    /// States of lift buttons independently on where it is - inside or outside the lift.
    /// </summary>
    vector<bool> buttons;

    /// <summary>
    /// The function is called on every floor to process further movement.
    /// </summary>
    void move_step()
    {
        // Moving down, check if there is a new target below the current one
        if (target_floor < current_floor)
        {
            for (int i = target_floor; i >= 0; i--)
                if (buttons[i])
                    target_floor = i;
        }
        // Moving up, check if there is a new target above the current one
        else if (target_floor > current_floor)
        {
            for (int i = target_floor; i < buttons.size(); i++)
                if (buttons[i])
                    target_floor = i;
        }
        // Waiting, check where is the most popular direction
        else
        {
            int lower_floor = current_floor;
            for (int i = current_floor; i >= 0; i--)
                if (buttons[i])
                    lower_floor = i;

            int upper_floor = current_floor;
            for (int i = current_floor; i < buttons.size(); i++)
                if (buttons[i])
                    upper_floor = i;

            target_floor = (current_floor - lower_floor) > (upper_floor - current_floor) ? lower_floor : upper_floor;
        }
        // Get the new direction
        int dir = 0;
        if (target_floor < current_floor)
            dir = -1;
        else if (target_floor > current_floor)
            dir = 1;
        // Reset intermediate button states
        // passengers passendgers are supposed to go in and out of the lift by the move
        for (int i = current_floor; i != target_floor; i += dir)
            buttons[i] = false;
        // Move to the next floor
        current_floor += dir;
    }
};

static void check_step(int current_floor, int target_floor, const vector<int> &pressed_buttons, int expected_target_floor, int expected_current_floor)
{
    LiftController lift;
    lift.current_floor = current_floor;
    lift.target_floor = target_floor;
    for (int b : pressed_buttons)
        lift.buttons[b] = true;

    cout << "When on " << current_floor;
    if (lift.current_floor == lift.target_floor)
        cout << " and waiting";
    else
        cout << " and moving to " << target_floor;
    cout << " and pressing [";
    for (int i = 0; i < pressed_buttons.size(); i++)
        cout << pressed_buttons.at(i) << (i < pressed_buttons.size() - 1 ? ", " : "");
    cout << "]";

    lift.move_step();

    cout
        << " then new target is " << lift.target_floor
        << " and new current is " << lift.current_floor
        << endl;

    bool target_ok = lift.target_floor == expected_target_floor;
    bool current_ok = lift.current_floor == expected_current_floor;

    if (target_ok && current_ok)
        cout << "    OK";
    else if (!target_ok)
        cout << "    FAILED! Expected target floor is" << expected_target_floor;
    else
        cout << "    FAILED! Expected current floor is" << expected_current_floor;
    cout << endl;
}

int main()
{
    check_step(0, 0, {}, 0, 0);
    check_step(0, 0, { 2 }, 2, 1);
    check_step(4, 4, { 4 }, 4, 4);
    check_step(4, 4, { 3, 5 }, 5, 5);
    check_step(4, 4, { 3, 2, 5 }, 2, 3);
    check_step(0, 1, { 1 }, 1, 1);
    check_step(0, 1, { 2 }, 2, 1);
    check_step(4, 7, { 6, 3}, 7, 5);
    check_step(4, 7, { 8, 3 }, 8, 5);
    check_step(8, 8, { 5, 2, 6 }, 2, 7);
    check_step(8, 7, { 8 }, 7, 7);
    check_step(8, 0, { 4, 8, 6 }, 0, 7);
}
