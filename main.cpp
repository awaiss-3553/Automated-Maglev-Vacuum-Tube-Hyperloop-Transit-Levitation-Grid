#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class MagneticQuenchException : public exception {
private:
    string faultMessage;

public:
    MagneticQuenchException(string msg) : faultMessage(msg) {}

    const char* what() const noexcept override {
        return faultMessage.c_str();
    }
};

template <typename T>
class LevitationGapLog {
private:
    T clearances[3];
    int count;

public:
    LevitationGapLog() : count(0) {}

    void recordGap(T val) {
        if (count < 3) {
            clearances[count++] = val;
        }
    }

    T getMinClearance() const {
        if (count == 0) {
            return 0;
        }
        T minGap = clearances[0];
        for (int i = 1; i < count; i++) {
            if (clearances[i] < minGap) {
                minGap = clearances[i];
            }
        }
        return minGap;
    }
};

class VacuumSubstation {
private:
    string sectorCode;
    double tubePressurePa;

public:
    VacuumSubstation(string code, double pressure) : sectorCode(code), tubePressurePa(pressure) {}

    void reportTubeVacuum() const {
        cout << "Linked to Vacuum Sector [" << sectorCode << "] at "
             << fixed << setprecision(1) << tubePressurePa << " Pa." << endl;
    }
};

class LinearInductionMotor {
private:
    double statorTempCelsius;

public:
    LinearInductionMotor(double temp) : statorTempCelsius(temp) {}

    void verifyPropulsionCoils() const {
        if (statorTempCelsius > 135.0) {
            throw MagneticQuenchException("THERMAL FAULT: Linear stator coils exceeded 135 C limit.");
        }
        cout << "Linear induction stator operating at " << fixed << setprecision(1)
             << statorTempCelsius << " C." << endl;
    }
};

class HyperloopTransitUnit {
protected:
    string podID;
    bool levitating;

public:
    static int activePods;

    HyperloopTransitUnit(string id) : podID(id), levitating(true) {
        activePods++;
    }

    virtual ~HyperloopTransitUnit() {
        activePods--;
    }

    virtual void runCorridorTelemetry() = 0;

    friend class TransitDispatchController;

    friend ostream& operator<<(ostream& out, const HyperloopTransitUnit& unit) {
        out << "[Maglev Pod: " << unit.podID << " | Bogie: " << (unit.levitating ? "LEVITATING" : "SKID-LOCKED") << "]";
        return out;
    }
};

int HyperloopTransitUnit::activePods = 0;

class HalbachArrayModule : virtual public HyperloopTransitUnit {
protected:
    double airGapMm;

public:
    HalbachArrayModule(string id, double gap) : HyperloopTransitUnit(id), airGapMm(gap) {}

    void checkMagneticLevitation() {
        if (airGapMm < 8.0) {
            throw MagneticQuenchException("CLEARANCE BREACH: Magnetic air-gap dropped below 8.0 mm safety threshold.");
        }
        cout << "Halbach permanent array [" << podID << "] air-gap stabilized at " << airGapMm << " mm." << endl;
    }
};

class CabinLifeSupportModule : virtual public HyperloopTransitUnit {
protected:
    double cabinPressureKPa;

public:
    CabinLifeSupportModule(string id, double pressure) : HyperloopTransitUnit(id), cabinPressureKPa(pressure) {}

    void verifyCabinSeal() {
        cout << "Passenger bulkhead [" << podID << "] internal pressure: " << cabinPressureKPa << " kPa." << endl;
    }
};

class VacuumMaglevPod : public HalbachArrayModule, public CabinLifeSupportModule {
private:
    LinearInductionMotor propulsion;
    VacuumSubstation* corridorSubstation;
    LevitationGapLog<double> sensorLog;
    double cruiseSpeedKmh;

public:
    VacuumMaglevPod(string id, double gapMm, double cabinKPa, double statorTemp, VacuumSubstation* substation, double speed)
        : HyperloopTransitUnit(id),
          HalbachArrayModule(id, gapMm),
          CabinLifeSupportModule(id, cabinKPa),
          propulsion(statorTemp),
          corridorSubstation(substation),
          cruiseSpeedKmh(speed) {
        sensorLog.recordGap(gapMm + 1.2);
        sensorLog.recordGap(gapMm);
        sensorLog.recordGap(gapMm + 0.5);
    }

    ~VacuumMaglevPod() {
        cout << "Pod " << podID << " docked at airlock gate and magnetic bogies grounded." << endl;
    }

    bool operator>(const VacuumMaglevPod& other) const {
        return this->cruiseSpeedKmh > other.cruiseSpeedKmh;
    }

    void runCorridorTelemetry() override {
        cout << "\n--- Vacuum Maglev Pod Telemetry: " << *this << " ---" << endl;
        if (corridorSubstation != nullptr) {
            corridorSubstation->reportTubeVacuum();
        }
        propulsion.verifyPropulsionCoils();
        checkMagneticLevitation();
        verifyCabinSeal();
        cout << "Minimum Recorded Air-Gap: " << fixed << setprecision(1) << sensorLog.getMinClearance() << " mm" << endl;
        cout << "Corridor Cruise Velocity: " << cruiseSpeedKmh << " km/h" << endl;
    }
};

class TransitDispatchController {
public:
    void engageEddyCurrentBrake(HyperloopTransitUnit& unit) {
        unit.levitating = false;
        cout << "Dispatch Override -> Eddy-current emergency braking engaged on " << unit.podID << endl;
    }
};

int main() {
    VacuumSubstation mainTube("TUBE-ALPHA-09", 95.0);

    VacuumMaglevPod* podExpress = new VacuumMaglevPod("HYPER-POD-01", 14.5, 101.3, 88.0, &mainTube, 1080.0);
    VacuumMaglevPod* podFreight = new VacuumMaglevPod("HYPER-CARGO-02", 6.2, 98.5, 112.4, &mainTube, 940.0);

    HyperloopTransitUnit* transitFleet[2] = { podExpress, podFreight };

    for (int i = 0; i < 2; i++) {
        try {
            transitFleet[i]->runCorridorTelemetry();
        } catch (const MagneticQuenchException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    if (*podExpress > *podFreight) {
        cout << "\nVelocity Benchmark: HYPER-POD-01 maintains higher vacuum corridor cruise speed." << endl;
    }

    TransitDispatchController dispatch;
    dispatch.engageEddyCurrentBrake(*podExpress);

    cout << "\nActive Hyperloop Pods: " << HyperloopTransitUnit::activePods << endl;

    for (int i = 0; i < 2; i++) {
        delete transitFleet[i];
    }

    cout << "Active Pods After Airlock Docking: " << HyperloopTransitUnit::activePods << endl;

    return 0;
}
