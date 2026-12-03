#include <iostream>
#include <limits>
#include <random>
#include <cmath>
#include <algorithm>
#include <unordered_set>

#include "Sim.h"
#include "Trader.h"
#include "Order.h"
#include "Product.h"
#include "Society.h"
#include "Plan.h"
#include "Constants.h"

Trader::Trader() : Firm() {}

Logger::Client Trader::get_client_type() {
    return Logger::TRADER;
}

void Trader::add_to_catalog(Product * product) {
    catalog.insert(product);
}

void Trader::initialize_inventory() {
    // # Testing
    std::cout << "[Trader] Initializing inventory..."
              << std::endl;

    select_and_order_most_profitable_export();
}

double Trader::get_ce_value(Product * product) {
    std::uniform_real_distribution<double> price_variation(
        -CE_PRICE_VARIATION,
        CE_PRICE_VARIATION
    );

    double variation =
        price_variation(Sim::get_random_generator());

    return product->price_per_unit
        * get_melt()
        * (1.0 + variation);
}

double Trader::get_melt() {
    return MELT;
}

double Trader::get_ce_import_price(Product * product) {
    return get_ce_value(product);
}

double Trader::trade_labor_per_unit(Product * product) {
    return std::max(
        1e-9,
        Society::get_instance()->
            get_underlying_living_labor_per_unit(product)
            * TRADE_LABOR_COST_MULT
    );
}

bool Trader::should_import(
    Order * order,
    double domestic_cost
) {
    double ce_price =
        get_ce_import_price(order->product);

    double labor_cost_per_unit =
        trade_labor_per_unit(order->product);

    double import_price_per_unit =
        ce_price / get_melt()
        + labor_cost_per_unit;

    double import_cost =
        import_price_per_unit * order->quantity;

    if (import_cost >= domestic_cost) {
        return false;
    }

    import_ce_prices[order] = ce_price;

    import_lte_prices[order] =
        import_price_per_unit;

    return true;
}

double Trader::get_import_lte_price(Order * order) {
    auto it = import_lte_prices.find(order);

    if (it == import_lte_prices.end()) {
        return 0.0;
    }

    return it->second;
}

bool Trader::receive_import_order(Order * order) {
    if (!order ||
        order->quantity <= 0 ||
        !order->customer ||
        !import_ce_prices.count(order)) {
        return false;
    }

    std::cout << "[Trader] Import order received: Product "
              << order->product->id
              << ", Quantity: "
              << order->quantity
              << std::endl;

    pending_import_orders.push_back(order);

    return true;
}

Plan * Trader::draft_trade_plan(
    Order * order,
    double input_cost
) {
    if (!order || order->quantity <= 0) {
        return nullptr;
    }

    recorded_living_labor_per_unit[order->product] =
        trade_labor_per_unit(order->product);

    Plan * plan = new Plan{};

    plan->order = order;

    plan->firm = this;

    plan->local_work_hours_daily =
        Society::get_instance()->
            get_current_work_hours_daily();

    plan->workers =
        get_available_workers(order);

    if (plan->workers.empty()) {
        log_drafting_failure_workers(order->product);

        delete plan;

        return nullptr;
    }

    order->predicted_turnaround_time =
        predict_turnaround_time(plan);

    plan->quantity_remaining =
        order->quantity;

    plan->raw_materials_budget =
        input_cost;

    plan->labor_budget =
        predict_labor_hours(
            order,
            plan->workers
        );

    plan->machinery_budget = 0.0;

    plan->debt =
        plan->raw_materials_budget
        + plan->labor_budget
        + plan->machinery_budget;

    std::cout << "[Trader] Trade plan drafted."
              << std::endl;

    std::cout << "  Product: "
              << order->product->id
              << std::endl;

    std::cout << "  Quantity: "
              << order->quantity
              << std::endl;

    std::cout << "  Input budget: "
              << plan->raw_materials_budget
              << std::endl;

    std::cout << "  Labor budget: "
              << plan->labor_budget
              << std::endl;

    std::cout << "  Workers: "
              << plan->workers.size()
              << std::endl;

    return plan;
}

void Trader::select_and_order_most_profitable_export() {
    // # Testing
    std::cout << "[Trader] Searching for profitable exports..."
              << std::endl;

    // Do not place another export order while
    // an existing export order or plan is pending.
    if (!export_ce_prices.empty()) {
        return;
    }

    for (const auto& entry : product_to_outbound_orders) {
        if (!entry.second.empty()) {
            std::cout << "[Trader] Outstanding order exists."
                      << std::endl;

            return;
        }
    }

    Product * best_product = nullptr;

    double best_profit = 0.0;

    double best_ce_price = 0.0;

    for (Product * product :
         Society::get_instance()->get_products()) {

        if (Society::get_instance()->
            get_suppliers(product).empty()) {
            continue;
        }

        double ce_price =
            get_ce_value(product);

        double trade_labor_cost =
            trade_labor_per_unit(product);

        double profit =
            ce_price / get_melt()
            - product->price_per_unit
            - trade_labor_cost;

        // # Testing
        std::cout << "[Trader] Product "
                  << product->id
                  << " profitability: "
                  << profit
                  << std::endl;

        if (profit > best_profit) {
            best_profit = profit;

            best_product = product;

            best_ce_price = ce_price;
        }
    }

    if (!best_product) {
        std::cout << "[Trader] No profitable export found."
                  << std::endl;

        return;
    }

    double cash_shortfall =
        CASH_THRESHOLD - cash_balance;

    int quantity = static_cast<int>(
        std::ceil(
            (cash_shortfall / best_ce_price)
            * EXPORT_ORDER_MULTIPLIER
        )
    );

    // # Testing
    std::cout << "[Trader] Selected product "
              << best_product->id
              << " with profitability "
              << best_profit
              << std::endl;

    std::cout << "[Trader] Cash shortfall: "
              << cash_shortfall
              << std::endl;

    std::cout << "[Trader] Expected CE price per unit: "
              << best_ce_price
              << std::endl;

    std::cout << "[Trader] Ordering quantity: "
              << quantity
              << std::endl;

    if (quantity <= 0) {
        return;
    }

    Order * order = new Order(
        best_product,
        quantity,
        this,
        FIRM_STOCKPILE_DURATION
            * FIRM_REORDER_MAX_PROP
    );

    if (!send_order(order)) {
        std::cout << "[Trader] Order failed."
                  << std::endl;

        delete order;

        return;
    }

    // send_order stores the order returned by
    // the selected producer.
    for (Order * accepted :
         product_to_outbound_orders[best_product]) {

        export_ce_prices[accepted] =
            best_ce_price;
    }

    delete order;

    std::cout << "[Trader] Order successfully placed."
              << std::endl;
}

void Trader::receive_shipment(Plan * plan) {
    Order * order = plan->order;

    Product * product = order->product;

    int quantity = static_cast<int>(
        order->quantity - plan->quantity_remaining
    );

    auto price = export_ce_prices.find(order);

    if (price == export_ce_prices.end()) {
        Firm::receive_shipment(plan);

        return;
    }

    double ce_price = price->second;

    double input_cost =
        product->price_per_unit * quantity;

    export_ce_prices.erase(price);

    // Receive the domestic goods and pay the producer
    // using the existing Firm shipment mechanism.
    Firm::receive_shipment(plan);

    if (quantity <= 0) {
        return;
    }

    // Create an order representing the export activity.
    Order * export_order = new Order(
        product,
        quantity,
        this,
        FIRM_STOCKPILE_DURATION
            * FIRM_REORDER_MAX_PROP
    );

    export_ce_prices[export_order] =
        ce_price;

    export_input_costs[export_order] =
        input_cost;

    pending_export_orders.push_back(export_order);

    std::cout << "[Trader] Goods received for export."
              << std::endl;
}

void Trader::process_pending_import_orders() {
    for (auto it = pending_import_orders.begin();
         it != pending_import_orders.end();) {

        Order * order = *it;

        double ce_price =
            import_ce_prices.at(order);

        double cash_cost =
            ce_price * order->quantity;

        if (cash_balance < cash_cost) {
            ++it;

            continue;
        }

        // Convert the CE purchase cost into LTE units.
        double input_cost =
            cash_cost / get_melt();

        Plan * plan =
            draft_trade_plan(
                order,
                input_cost
            );

        if (!plan) {
            ++it;

            continue;
        }

        if (!start_trade_plan(plan)) {
            delete plan;

            ++it;

            continue;
        }

        // Purchase the foreign goods.
        cash_balance -= cash_cost;

        // Record the imported goods as reserved
        // inventory belonging to the plan.
        plan->inventory[order->product] =
            order->quantity;

        plan->outlays[order->product] =
            order->quantity;

        // Record the import input expense in LTE units.
        account -= input_cost;

        std::cout << "[Trader] Import plan started."
                  << std::endl;

        it = pending_import_orders.erase(it);
    }
}

void Trader::process_pending_export_orders() {
    for (auto it = pending_export_orders.begin();
         it != pending_export_orders.end();) {

        Order * order = *it;

        Product * product = order->product;

        if (get_inventory_level(product) <
            order->quantity) {

            ++it;

            continue;
        }

        double input_cost =
            export_input_costs.at(order);

        Plan * plan =
            draft_trade_plan(
                order,
                input_cost
            );

        if (!plan) {
            ++it;

            continue;
        }

        // Reserve the domestic goods for the export plan.
        if (!remove_input_from_inventory(
                product,
                order->quantity,
                plan->inventory
            )) {

            delete plan;

            ++it;

            continue;
        }

        plan->outlays = plan->inventory;

        if (!start_trade_plan(plan)) {
            return_inputs_to_inventory(plan->inventory);

            delete plan;

            ++it;

            continue;
        }

        std::cout << "[Trader] Export plan started."
                  << std::endl;

        it = pending_export_orders.erase(it);
    }
}

void Trader::execute_trade_plans() {
    std::unordered_set<Plan *> completed_plans;

    for (Plan * plan : plans_in_progress) {
        if (!is_within_work_schedule(plan)) {
            continue;
        }

        if (plan->order->status !=
            Order::kOrderInProgress) {
            continue;
        }

        advance_trade_plan(plan);

        if (plan->quantity_remaining <= 0.0) {
            complete_trade_plan(plan);

            completed_plans.insert(plan);
        }
    }

    for (Plan * plan : completed_plans) {
        plans_in_progress.erase(plan);
    }
}

void Trader::complete_trade_plan(Plan * plan) {
    Order * order = plan->order;

    Product * product = order->product;

    int quantity = order->quantity;

    order->status = Order::kOrderFinished;

    if (export_ce_prices.count(order)) {
        // Export plan completed.
        double ce_price =
            export_ce_prices.at(order);

        double cash_received =
            ce_price * quantity;

        cash_balance += cash_received;

        // Settle the plan using the LTE equivalent
        // of the export revenue.
        double export_revenue_lte =
            cash_received / get_melt();

        process_payment(
            plan,
            export_revenue_lte
        );

        export_ce_prices.erase(order);

        export_input_costs.erase(order);

        std::cout << "[Trader] Export completed."
                  << std::endl;

        std::cout << "  Product: "
                  << product->id
                  << std::endl;

        std::cout << "  Quantity: "
                  << quantity
                  << std::endl;

        std::cout << "  Cash received: "
                  << cash_received
                  << std::endl;

        std::cout << "  Cash balance: "
                  << cash_balance
                  << std::endl;

    } else {
        // Import plan completed.
        // Deliver the imported goods to the customer.
        order->customer->receive_shipment(plan);

        import_ce_prices.erase(order);

        import_lte_prices.erase(order);

        std::cout << "[Trader] Import completed."
                  << std::endl;

        std::cout << "  Product: "
                  << product->id
                  << std::endl;

        std::cout << "  Quantity: "
                  << quantity
                  << std::endl;
    }

    plan->inventory.clear();

    finish_trade_plan(plan);
}

void Trader::on_time_step() {
    update_demands();

    // Execute existing import and export plans.
    execute_trade_plans();

    // Draft and start new plans.
    process_pending_import_orders();

    process_pending_export_orders();

    if (!plans_in_progress.empty()) {
        log_plans();
    }

    if (Society::get_instance()->
        is_within_work_schedule()) {

        update_recent_labor_hours();
    }

    double firm_busyness = get_busyness();

    log_busyness(firm_busyness);

    if (Sim::get_current_time_step()
        % BUSYNESS_AVERAGING_WINDOW == 0) {

        if (Society::get_instance()->
            get_firms().size() > 1) {

            transfer_surplus_workers();
        }
    }

    log_account();

    // # Testing
    std::cout << "\n[Trader] Time step: "
              << Sim::get_current_time_step()
              << std::endl;

    std::cout << "  LTE Account: "
              << account
              << std::endl;

    std::cout << "  Cash Balance: "
              << cash_balance
              << std::endl;

    std::cout << "  Active trade plans: "
              << plans_in_progress.size()
              << std::endl;

    std::cout << "  Inventory:"
              << std::endl;

    if (input_inventory.empty()) {
        std::cout << "    Empty"
                  << std::endl;
    } else {
        for (const auto& entry : input_inventory) {
            std::cout << "    Product "
                      << entry.first->id
                      << ": "
                      << entry.second
                      << " units"
                      << std::endl;
        }
    }

    if (cash_balance < CASH_THRESHOLD) {
        std::cout
            << "[Trader] Cash below threshold. Checking exports."
            << std::endl;

        select_and_order_most_profitable_export();
    }
}