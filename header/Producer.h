#pragma once

#include <string>
#include <vector>

#include "Constants.h"
#include "Containers.h"
#include "Firm.h"

struct Order;
struct Product;
class Distributor;
struct Machine;
class Person;

class Producer : public Firm {
  public:
    Producer(
        const Set<Product *>& initial_catalog = {}
    );
    Logger::Client get_client_type() override;
    void add_to_catalog(Product * product) override;
    void initialize_inventory() override;
    bool can_produce(Product * product);
	Order * draft_plan_and_return_order(const Order * order);
	void drop_order(Firm * customer);
	void pursue_order(Firm * customer);

  private:
    Map<Firm *, Plan *> customer_to_draft_plan;

    double get_max_order_quantity(
        const Order * order,
        std::vector<Product *>& missing_resources
    );
    void log_dropped_order(const Order * order);
    
};
