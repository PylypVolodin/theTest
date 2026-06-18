#include <mavsdk/mavsdk.h>
#include <mavsdk/plugins/action/action.h>
#include <mavsdk/plugins/telemetry/telemetry.h>
#include <iostream>
#include <chrono>
#include <thread>

using namespace mavsdk;
using std::chrono::seconds;
using std::this_thread::sleep_for;

int main() {
    Mavsdk mavsdk{Mavsdk::Configuration{Mavsdk::ComponentType::GroundStation}};
    
    ConnectionResult connection_result = mavsdk.add_any_connection("udp://0.0.0.0:14551");
    if (connection_result != ConnectionResult::Success) {
        printf("\nConnection failed");
        return 1;
    }
    printf("\nListening for ArduPilot heartbeats on port 14551...");
    
    std::shared_ptr<System> system = nullptr;
    while (true) {
        auto active_systems = mavsdk.systems();
        if (!active_systems.empty()) {
            system = active_systems.front();
            break;
        }
        printf("\nWaiting for MAVLink packet streams...");
        sleep_for(seconds(1));
    }
    printf("\nArduPilot System Detected!");

    auto telemetry = Telemetry{system};
    auto action = Action{system};

    while (!telemetry.health().is_home_position_ok) {
        printf("\nWaiting for drone valid GPS position...");
        sleep_for(seconds(1));
    }
    Telemetry::Position current_position = telemetry.position();
    printf("\nGPS position %f %f %f\n\n", current_position.latitude_deg, current_position.longitude_deg);
    float absolute_ground_zero = current_position.absolute_altitude_m - current_position.relative_altitude_m;

    if (action.set_takeoff_altitude(15.0f) != Action::Result::Success) {
        printf("Takeoff failed. Exit");
        return 1;
    }
    printf("Hovering on 15 meters\n");


    printf("\nArming...");
    if (action.arm() != Action::Result::Success) {
        printf("Arming failed. Exit");
        return 1;
    }
    printf("Armed\n");

    printf("Initiating Takeoff...\n");
    if (action.takeoff() != Action::Result::Success) {
        printf("Takeoff command rejected. Exit\n");
        return 1;
    }

    // Fly and hold for 10 seconds
    for (int i = 0; i<15; i++ ) {
        Telemetry::Position live_position = telemetry.position();
        printf("GPS position %f %f %f\n", live_position.latitude_deg, live_position.longitude_deg
        , live_position.relative_altitude_m);
        if (live_position.relative_altitude_m > 14.5) break;
        sleep_for(seconds(1));
    }
    printf("\nHovering on 15 metersfor 5 seconds\n");
    sleep_for(seconds(5));


    printf("\nDiscent to 10 meters\n");
        auto goto_rs =  action.goto_location( current_position.latitude_deg,  current_position.longitude_deg, absolute_ground_zero + 10,  telemetry.heading().heading_deg);
        if (goto_rs != Action::Result::Success) {
        printf("nDiscent to 10 meters failed. Exit");
        return 1;
    }

    for (int i = 0; i<100; i++ ) {
        Telemetry::Position live_position = telemetry.position();
        printf("GPS position %f %f %f\n", live_position.latitude_deg, live_position.longitude_deg
            , live_position.relative_altitude_m);
        if (live_position.relative_altitude_m < 10.5) break;
        sleep_for(seconds(1));
    }


    printf("\nHovering on 10 meters for 5 seconds\n");
    sleep_for(seconds(5));

    std::cout << "Landing...\n" << std::endl;
    const Action::Result land_result = action.land();
    if (land_result != Action::Result::Success) {
        printf("\nLanding failed: ");
        return 1;
    }

    while(true){  // landing until OnGround
        sleep_for(seconds(2));
        if(telemetry.landed_state() == Telemetry::LandedState::OnGround) break;
        Telemetry::Position live_position = telemetry.position();
        printf("GPS position %f %f %f\n", live_position.latitude_deg, live_position.longitude_deg
        , live_position.relative_altitude_m);
    }
    printf("Landed\n");

    printf("Sending disarm command...\n");
    if (action.disarm() == Action::Result::Success) {
        printf("\nMotors successfully disarmed.");
    } else {
        printf("\nDisarm rejected!");
    }

    while (telemetry.armed()) {  // wait for disarm
        sleep_for(seconds(1));
    }
    printf("\nDrone safely landed and disarmed. Exiting program.");
    return 0;
}

// ~/ardupilot/ArduCopter$ sim_vehicle.py --map --console --out=127.0.0.1:14551


