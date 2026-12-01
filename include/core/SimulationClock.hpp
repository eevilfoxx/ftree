#pragma once

namespace ftree::core {

class SimulationClock {
public:
    SimulationClock() : currentYear_(0) {}
    
    void nextYear();
    
    int currentYear() const { return currentYear_; }
    
    void reset();
    void restoreYear(int year);
    
private:
    int currentYear_;
};

} // namespace ftree::core
