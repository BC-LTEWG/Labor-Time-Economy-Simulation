#include "Constants.h"
#include "Logger.h"
#include "Sim.h"

Sim& Sim::get_instance() {
    static Sim sim;
    return sim;
}

void Sim::run(SimArgs& args) {
    Sim& sim = get_instance();
    sim.set_params(args);
    sim.run();
}

unsigned int Sim::get_num_people() {
    return get_instance().args.num_people;
}

unsigned int Sim::get_work_hours_daily() {
    return get_instance().args.work_hours_daily;
}

unsigned int Sim::get_work_days_weekly() {
    return get_instance().args.work_days_weekly;
}

unsigned int Sim::get_num_goods() {
    return get_instance().args.num_goods;
}

unsigned int Sim::get_num_machines() {
    return get_instance().args.num_machines;
}

unsigned int Sim::get_max_num_inputs_goods() {
    return get_instance().args.max_num_inputs;
}

unsigned int Sim::get_max_num_inputs_machines() {
    return PRODUCT_NUM_INPUT_MACHINES_MAX;
}

unsigned int Sim::get_num_producers() {
    return get_instance().args.num_producers;
}

unsigned int Sim::get_num_distributors() {
    return get_instance().args.num_distributors;
}

unsigned int Sim::get_num_abilities() {
    return get_instance().args.num_abilities;
}

double Sim::get_ability_stddev() {
    return get_instance().args.ability_stddev;
}

double Sim::get_annual_sickness_chance() {
    return get_instance().args.sickness_chance;
}

double Sim::get_difficulty_of_production() {
    return get_instance().args.difficulty_of_production;
}

double Sim::get_product_consumption_mult() {
    return get_instance().args.consumption_demand_level;
}

int Sim::get_public_sector_expansion_period() {
    return get_instance().args.public_sector_expansion_period;
}

int Sim::get_work_week_adjustment_period() {
    return get_instance().args.work_week_adjustment_period;
}

std::string Sim::get_initial_price_mode() {
    return get_instance().args.init_price_mode;
}

double Sim::get_desired_work_hour_ratio() {
    return get_instance().args.desired_work_hour_ratio;
}

bool Sim::is_trade_enabled() {
    return get_instance().args.trade_enabled;
}

bool Sim::is_retirement_enabled() {
    return get_instance().args.retirement_enabled;
}

bool Sim::does_json() {
    return get_instance().args.json;
}

int Sim::get_current_time_step() {
	return get_instance().current_time_step;
}

std::mt19937& Sim::get_random_generator() {
    return get_instance().gen;
}

void Sim::set_params(SimArgs& args) {
    this->args = args;
    if(this->args.fixed_seed) {
        seed = args.seed;
    } else {
        seed = rd();
    }
    gen.seed(seed);
    Logger::log(
            Logger::SIMULATION,
            0,
            "random_seed",
            LogPair("value", seed)
            );
}

Sim::Sim() {}

void Sim::run() {
    society = Society::get_instance();
    for (std::size_t i = 0; i < args.time_steps; ++i) {
        society->on_time_step();
        ++current_time_step;
    }
}
