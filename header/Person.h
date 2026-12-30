#pragma once

#include <vector>
#include "Agent.h"
#include "Containers.h"

struct ConsumerGood;
struct Plan;
struct Product;
class Distributor;
class Firm;
class Society;

struct Ability {
    Ability();
    int id;
};

class Person : public Agent {
  public:
    enum HealthStatus { HEALTHY, UNHEALTHY };
	
    Person();
    unsigned int get_id() override;
	void on_time_step() override;
  
    Map<Ability *, double>& get_abilities();
    double get_busyness();
    void update_busyness();
    double get_account();
    void train(Map<Ability *, double>& target_abilities);
    HealthStatus get_health_status();
    float productivity();
    double suitability(std::vector<Ability *>& required_abilities);
    void register_hours_worked(double hours_worked);
    bool charge(double cost);
    void purchase_good(ConsumerGood * consumer_good, int quantity);
    void set_firm(Firm *);
    void set_plan(Plan *);
    Firm * get_firm();
  
  private:
    unsigned int id;
    Map<Ability *, double> abilities;
    int age;
    HealthStatus health_status;
    Map<ConsumerGood *, int> inventory;
    Map<ConsumerGood *, double> to_consume;
    Firm * firm = nullptr;
    Plan * plan = nullptr;
    double account;
    double busyness_this_time_step = 0.0;
    double busyness = 0.0;
 	std::vector<Distributor *> ranked_distributors;
    static const char * health_status_names[];

    void consume();
	bool will_shop();
	void shop();
    bool will_retire();
	void retire();
	void update_health_status();
    void log_hours_worked(const double hours);
    void log_purchase(const Product * product, int quantity);
    void log_shopping();
    void log_shopping_deficit(double deficit);
    void log_placement();
    void log_abilities();
    void log_inventory();
    void log_account();
    void log_health_status();
    void log_consumption(const Product * product, const int quantity);
};
