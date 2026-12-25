# examples/tests: tests without the game

Some parts of the examples are only arithmetic and text: the names of keys and buttons (`common/keys.h`), the settings file (`common/ini.h`, `common/settings.h`), the menu (`common/menu_model.h`), the name hash (`common/hash.h`), the camera that follows (`05-camera/follow.h`) and the flight model (`08-fly/flight.h`). None of them calls the game or Windows, so they can be tested on any computer, in a second.

`tests.cpp` checks them. When you change one of these files, run the tests before you start the game.

## On Windows

In "x64 Native Tools Command Prompt for VS 2022":

```bat
cd /d C:\modding-guide\examples\tests
run.bat
```

## On Linux or a Mac

With g++ or clang++:

```sh
cd examples/tests
c++ -std=c++17 -Wall -Wextra tests.cpp -o tests && ./tests
```

## What you should see

The last line is `116 checks, 0 failed`. A check that fails prints a line with `FAILED`, the file, the line number and the check, and the program ends with exit code 1.
