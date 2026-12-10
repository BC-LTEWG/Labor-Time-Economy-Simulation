#pragma once

#include "Firm.h"

class Trader : public Firm {
public:
    Trader();
    Logger::Client get_client_type() override;
    void add_to_catalog(Product * product) override;
    void initialize_inventory() override;
    void on_time_step() override;
    double get_ce_import_price(Product * product);
    bool receive_import_order(Order * order);
    bool should_import(Order * order);

private:
    double cash_balance = 0.0;
    std::unordered_map<Order *, double> ce_import_prices;
    std::unordered_map<Order *, double> export_ce_prices;
    std::unordered_map<Order *, double> export_input_costs;
    std::vector<Order *> pending_import_orders;
    std::vector<Order *> pending_export_orders;
    double get_ce_value(Product * product);
    double get_melt();
    double trade_labor_cost_per_unit(Product * product);
    void receive_shipment(Plan * plan) override;
    void select_and_order_most_profitable_export();
    Product * select_most_profitable_export(double& best_ce_price);
    void order_export(Product * product, double ce_price);
    void process_pending_import_orders();
    void process_pending_export_orders();
    void initialize_plan_budget(Plan * plan) override;
    void adjust_quantity_for_deadline(Plan * plan) override;
    bool reserve_plan_inputs(Plan * plan) override;
    double calculate_quantity_produced_from_worker_suitability(Plan * plan) override;
    void get_step_inputs(Plan * plan, double quantity_produced,
        double portion_of_hour_worked,
        std::unordered_map<Product *, double>& needed_this_step) override;
    void deliver_plan_output(Plan * plan) override;
    void settle_unused_plan_inputs(Plan * plan) override;
    void update_plan_price(Plan * plan) override;
    double estimate_labor_per_unit(Product * product) override;
};
