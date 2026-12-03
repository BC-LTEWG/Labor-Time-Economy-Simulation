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

    bool should_import(
        Order * order,
        double domestic_cost
    );

    double get_import_lte_price(Order * order);

private:
    double cash_balance = 0.0;

    std::unordered_map<Order *, double> import_ce_prices;
    std::unordered_map<Order *, double> import_lte_prices;

    std::unordered_map<Order *, double> export_ce_prices;
    std::unordered_map<Order *, double> export_input_costs;

    std::vector<Order *> pending_import_orders;
    std::vector<Order *> pending_export_orders;

    double get_ce_value(Product * product);

    double get_melt();

    double trade_labor_per_unit(Product * product);

    Plan * draft_trade_plan(
        Order * order,
        double input_cost
    );

    void receive_shipment(Plan * plan) override;

    void select_and_order_most_profitable_export();

    void process_pending_import_orders();

    void process_pending_export_orders();

    void execute_trade_plans();

    void complete_trade_plan(Plan * plan);
};