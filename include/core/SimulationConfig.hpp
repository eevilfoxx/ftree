#pragma once

#include <string>
#include <stdexcept>
#include <vector>

namespace ftree::core {

struct SimulationConfig {
    int min_founder_age = 20;
    int max_founder_age = 40;

    double mortality_a = 0.001;
    double mortality_b = 0.0693;
    
    double base_conception_prob = 0.3;
    
    int min_marriage_age = 18;
    double age_diff_factor = 0.1;
    
    double prob_triple = 0.01;
    double prob_twin = 0.09;
    
    int max_person_age = 100;
    
    std::string male_names_file = "male_names.txt";
    std::string female_names_file = "female_names.txt";
    std::string surnames_file = "surnames.txt";
    
    static SimulationConfig loadFromFile(const std::string& filename);
    
    double getDouble(const std::string& key, double defaultValue = 0.0) const;
    int getInt(const std::string& key, int defaultValue = 0) const;
    std::string getString(const std::string& key, const std::string& defaultValue = "") const;
    
    bool has(const std::string& key) const;
    
    std::vector<std::string> getKeys() const;
    
    void validate() const;
};

} // namespace ftree::core
