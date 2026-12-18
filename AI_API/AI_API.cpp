// AI_API.cpp: definiuje punkt wejścia dla aplikacji.
//

#include "AI_API.h"
#include "dron_driver.h"
#include "httplib.h"
#include <iostream>
#include <string>
#include <atomic>
#include <charconv>
#include <system_error>
#include <ctime>
#include <chrono>
#include <cstdio>

using namespace std;
using namespace httplib;
using namespace chrono;

int main()
{
    Server srv;

	// Definicja typu komend sterowania dronem
	enum command { NONE, FORWARD, BACKWARD, LEFT, RIGHT, UPWARD, DOWNWARD };
	atomic <command> last_command{ NONE };

	// definicja typu nachylenia drona wzgledem osi pionowej (PAN)
	enum pan { PAN_NONE, PAN_LEFT, PAN_RIGHT };
    atomic<pan> last_pan{ PAN_NONE };
	atomic<int> pan_angle{ 0 };

	// definicja typu nachylenia drona wzgledem osi poziomej (PITCH)
	enum pitch { PITCH_NONE, PITCH_UP, PITCH_DOWN };
	atomic<pitch> last_pitch{ PITCH_NONE };
	atomic<int> pitch_angle{ 0 };

	// definicja typu nachylenia drona wzgledem osi podłużnej (ROLL)
	enum roll { ROLL_NONE, ROLL_LEFT, ROLL_RIGHT };
	atomic<roll> last_roll{ ROLL_NONE };
	atomic<int> roll_angle{ 0 };

    atomic<int> force{0};

    const auto start_time = steady_clock::now();

    srv.Get("/", [](const Request& req, Response& res) {
        res.set_content("Welcome to the AI API server!", "text/plain");
        });

    srv.Get("/hello", [](const Request& req, Response& res) {
        res.set_content("hello world", "text/plain");
        });

    srv.Get("/api", [](const Request& req, Response& res) {
        res.set_content("API endpoint", "text/plain");
        });


	// Definicja endpointów sterowania dronem
    srv.Get("/control/none", [](const Request& req, Response& res) {
        res.set_content("Control command 'none' received", "text/plain");
        });

    srv.Get("/control/forward", [](const Request& req, Response& res) {
        res.set_content("Control command 'forward' received", "text/plain");
       });

    srv.Get("/control/backward", [](const Request& req, Response& res) {
        res.set_content("Control command 'backward' received", "text/plain");
        });

    srv.Get("/control/left", [](const Request& req, Response& res) {
        res.set_content("Control command 'left' received", "text/plain");
        });

    srv.Get("/control/right", [](const Request& req, Response& res) {
        res.set_content("Control command 'right' received", "text/plain");
        });

    srv.Get("/control/set/force", [&force](const Request& req, Response& res) {
        if (!req.has_param("value")) {
            res.status = 400;
            res.set_content("Missing 'value' parameter", "text/plain");
            return;
        }

        const string raw = req.get_param_value("value");
        int val = 0;

        auto [ptr, ec] = from_chars(raw.data(), raw.data() + raw.size(), val);
        if (ec != errc{} || ptr != raw.data() + raw.size()) {
            res.status = 400;
            res.set_content("Invalid integer", "text/plain");
            return;
        }

        force.store(val, memory_order_relaxed);
        res.set_content("Force set to " + to_string(val), "text/plain");
	});

	srv.Get("/control/get/force", [&force](const Request& req, Response& res) {
		const int current_force = force.load(memory_order_relaxed);
		res.set_content("Current force: " + to_string(current_force), "text/plain");
	});

	srv.Get("/control/get/pan", [&last_pan, &pan_angle](const Request& req, Response& res) {
		res.set_content("Current pan: " + to_string(static_cast<int>(last_pan.load())) + ", angle: " + to_string(pan_angle.load()), "text/plain");
	});

	srv.Get("/control/get/pitch", [&last_pitch, &pitch_angle](const Request& req, Response& res) {
		res.set_content("Current pitch: " + to_string(static_cast<int>(last_pitch.load())) + ", angle: " + to_string(pitch_angle.load()), "text/plain");
	});

	srv.Get("/control/get/roll", [&last_roll, &roll_angle](const Request& req, Response& res) {
		res.set_content("Current roll: " + to_string(static_cast<int>(last_roll.load())) + ", angle: " + to_string(roll_angle.load()), "text/plain");
	});

	// Definicja endpointów sterowania nachyleniem drona (PAN)
	srv.Get("/control/pan/none", [](const Request& req, Response& res) {
		res.set_content("Pan command 'none' received", "text/plain");
	});

    srv.Get("/control/pan/left", [](const Request& req, Response& res) {
        res.set_content("Pan command 'left' received", "text/plain");
    });

    srv.Get("/control/pan/right", [](const Request& req, Response& res) {
        res.set_content("Pan command 'right' received", "text/plain");
    });

	// Definicja endpointów sterowania nachyleniem drona (PITCH)
	srv.Get("/control/pitch/none", [](const Request& req, Response& res) {
		res.set_content("Pitch command 'none' received", "text/plain");
	});
	srv.Get("/control/pitch/up", [](const Request& req, Response& res) {
		res.set_content("Pitch command 'up' received", "text/plain");
	});
	srv.Get("/control/pitch/down", [](const Request& req, Response& res) {
		res.set_content("Pitch command 'down' received", "text/plain");
	});

	// Definicja endpointów sterowania nachyleniem drona (ROLL)
	srv.Get("/control/roll/none", [](const Request& req, Response& res) {
		res.set_content("Roll command 'none' received", "text/plain");
	});
	srv.Get("/control/roll/left", [](const Request& req, Response& res) {
		res.set_content("Roll command 'left' received", "text/plain");
	});
	srv.Get("/control/roll/right", [](const Request& req, Response& res) {
		res.set_content("Roll command 'right' received", "text/plain");
	});

	srv.set_logger(
        [&force, start_time, &last_command, &last_pan, &pan_angle, &last_pitch, &pitch_angle, &last_roll, &roll_angle]
        (const Request& req, const Response& res) {
		const auto now_steady = steady_clock::now();
		const auto uptime_ms = duration_cast<milliseconds>(now_steady - start_time).count();

		const auto now_sys = system_clock::now();
		const auto epoch_ms = duration_cast<milliseconds>(now_sys.time_since_epoch()).count();
		const auto ms_part = epoch_ms % 1000;
        const time_t sec_part = static_cast<time_t>(epoch_ms / 1000);

		int current_force = force.load(memory_order_relaxed);

        cout << "[API] "
                << req.remote_addr << " "
                << req.method << " "
                << req.target
                << " -> " << res.status
                << endl;

        if (req.path == "/control/forward") {
			cout << uptime_ms << " ms since start" << endl;
            cout << "FORWARD" << endl;
			cout << "FORCE: " << force << endl;
			last_command = FORWARD;
			cout << uptime_ms << " ms since start" << endl;
        }
        else if (req.path == "/control/backward") {
            cout << uptime_ms << " ms since start" << endl;
            cout << "BACKWARD" << endl;
			cout << "FORCE: " << force << endl;
			last_command = BACKWARD;
            cout << uptime_ms << " ms since start" << endl;
        }
        else if (req.path == "/control/left") {
            cout << uptime_ms << " ms since start" << endl;
            cout << "LEFT" << endl;
            cout << "FORCE: " << force << endl;
			last_command = LEFT;
            cout << uptime_ms << " ms since start" << endl;
        }
        else if (req.path == "/control/right") {
            cout << uptime_ms << " ms since start" << endl;
            cout << "RIGHT" << endl;
            cout << "FORCE: " << force << endl;
			last_command = RIGHT;
            cout << uptime_ms << " ms since start" << endl;
        }
        else if (req.path == "/control/upward") {
            cout << uptime_ms << " ms since start" << endl;
            cout << "UPWARD" << endl;
            cout << "FORCE: " << force << endl;
			last_command = UPWARD;
            cout << uptime_ms << " ms since start" << endl;
        }
        else if (req.path == "/control/downward") {
            cout << uptime_ms << " ms since start" << endl;
            cout << "DOWNWARD" << endl;
            cout << "FORCE: " << force << endl;
            last_command = DOWNWARD;
            cout << uptime_ms << " ms since start" << endl;
        }
        else if (req.path == "/control/none") {
            cout << uptime_ms << " ms since start" << endl;
            cout << "NONE" << endl;
            cout << "FORCE: " << force << endl;
            last_command = NONE;
            cout << uptime_ms << " ms since start" << endl;
        }

        if (req.path == "/control/set/force") {
            cout << "SET/FORCE" << endl;
            cout << "FORCE: " << force << endl;
        }

		// Czyta zmienną last_pan i wypisuje jej wartość na konsolę w zależności od endpointu, który został wywołany.
		if (req.path == "/control/pan/left") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "PAN LEFT" << endl;
			last_pan = PAN_LEFT;
			pan_angle = pan_angle + 5;
			cout << uptime_ms << " ms since start" << endl;
		}
		else if (req.path == "/control/pan/right") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "PAN RIGHT" << endl;
			last_pan = PAN_RIGHT;
			pan_angle = pan_angle - 5;
			cout << uptime_ms << " ms since start" << endl;
		}
		else if (req.path == "/control/pan/none") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "PAN NONE" << endl;
			last_pan = PAN_NONE;
			pan_angle = pan_angle + 0;
			cout << uptime_ms << " ms since start" << endl;
		}

		// Czyta zmienną last_pitch i wypisuje jej wartość na konsolę w zależności od endpointu, który został wywołany.
		if (req.path == "/control/pitch/up") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "PITCH UP" << endl;
			last_pitch = PITCH_UP;
			pitch_angle = pitch_angle + 5;
			cout << uptime_ms << " ms since start" << endl;
		}
		else if (req.path == "/control/pitch/down") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "PITCH DOWN" << endl;
			last_pitch = PITCH_DOWN;
			pitch_angle = pitch_angle - 5;
			cout << uptime_ms << " ms since start" << endl;
		}
		else if (req.path == "/control/pitch/none") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "PITCH NONE" << endl;
			last_pitch = PITCH_NONE;
			pitch_angle = pitch_angle + 0;
			cout << uptime_ms << " ms since start" << endl;
		}

		// Czyta zmienną last_roll i wypisuje jej wartość na konsolę w zależności od endpointu, który został wywołany.
		if (req.path == "/control/roll/left") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "ROLL LEFT" << endl;
			last_roll = ROLL_LEFT;
			roll_angle = roll_angle + 5;
			cout << uptime_ms << " ms since start" << endl;
		}
		else if (req.path == "/control/roll/right") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "ROLL RIGHT" << endl;
			last_roll = ROLL_RIGHT;
			roll_angle = roll_angle - 5;
			cout << uptime_ms << " ms since start" << endl;
		}
		else if (req.path == "/control/roll/none") {
			cout << uptime_ms << " ms since start" << endl;
			cout << "ROLL NONE" << endl;
			last_roll = ROLL_NONE;
			roll_angle = roll_angle + 0;
			cout << uptime_ms << " ms since start" << endl;
		}

        

		// Tutaj znajduje się kod przetwarzający ostatnie polecenie i wypisujący je na konsolę. W przyszlości tu będzie kod wywolojący sterownik Chasing m2 pro
		if (last_command == FORWARD) {
			cout << "Last command: FORWARD" << endl; // to zamienić na wywołanie sterownika
		}
		else if (last_command == BACKWARD) {
			cout << "Last command: BACKWARD" << endl;
		}
		else if (last_command == LEFT) {
			cout << "Last command: LEFT" << endl;
		}
		else if (last_command == RIGHT) {
			cout << "Last command: RIGHT" << endl;
		}
		else if (last_command == UPWARD) {
			cout << "Last command: UPWARD" << endl;
		}
		else if (last_command == DOWNWARD) {
			cout << "Last command: DOWNWARD" << endl;
		}
		else if (last_command == NONE) {
			cout << "Last command: NONE" << endl;
		}

		// Tutaj znajduje się kod przetwarzający ostatnie polecenie PAN i wypisujący je na konsolę. W przyszlości tu będzie kod wywolojący sterownik Chasing m2 pro
		if (last_pan == PAN_LEFT) {
			cout << "Last pan: PAN_LEFT" << endl;
			cout << "Pan angle: " << pan_angle << endl;
		}
		else if (last_pan == PAN_RIGHT) {
			cout << "Last pan: PAN_RIGHT" << endl;
			cout << "Pan angle: " << pan_angle << endl;
		}
		else if (last_pan == PAN_NONE) {
			cout << "Last pan: PAN_NONE" << endl;
			cout << "Pan angle: " << pan_angle << endl;
		}

		// Tutaj znajduje się kod przetwarzający ostatnie polecenie PITCH i wypisujący je na konsolę. W przyszlości tu będzie kod wywolojący sterownik Chasing m2 pro
		if (last_pitch == PITCH_UP) {
			cout << "Last pitch: PITCH_UP" << endl;
			cout << "Pitch angle: " << pitch_angle << endl;
		}
		else if (last_pitch == PITCH_DOWN) {
			cout << "Last pitch: PITCH_DOWN" << endl;
			cout << "Pitch angle: " << pitch_angle << endl;
		}
		else if (last_pitch == PITCH_NONE) {
			cout << "Last pitch: PITCH_NONE" << endl;
			cout << "Pitch angle: " << pitch_angle << endl;
		}

		// Tutaj znajduje się kod przetwarzający ostatnie polecenie ROLL i wypisujący je na konsolę. W przyszlości tu będzie kod wywolojący sterownik Chasing m2 pro
		if (last_roll == ROLL_LEFT) {
			cout << "Last roll: ROLL_LEFT" << endl;
			cout << "Roll angle: " << roll_angle << endl;
		}
		else if (last_roll == ROLL_RIGHT) {
			cout << "Last roll: ROLL_RIGHT" << endl;
			cout << "Roll angle: " << roll_angle << endl;
		}
		else if (last_roll == ROLL_NONE) {
			cout << "Last roll: ROLL_NONE" << endl;
			cout << "Roll angle: " << roll_angle << endl;
		}

        

    });

    if (!srv.bind_to_port("127.0.0.1", 8080)) {
        cerr << "ERROR: Cannot bind to port 8080!" << endl;
        return 1;
    }

    cout << "Server bound to http://localhost:8080" << endl;

    if (!srv.listen_after_bind()) {
        cerr << "ERROR: Server stopped unexpectedly!" << endl;
        return 1;
    }

    return 0;
}