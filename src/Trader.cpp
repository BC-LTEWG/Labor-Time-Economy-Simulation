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

double Trader::trade_labor_cost_per_unit(Product * product) {
    return product->price_per_unit * TRADE_LABOR_COST_MULT;
}

bool Trader::should_import(Order * order) {
    double ce_price = get_ce_import_price(order->product);
    double labor_cost = trade_labor_cost_per_unit(order->product);
    double import_cost = ce_price / get_melt() + labor_cost;
    if (import_cost > order->product->price_per_unit) {
        return false;
    }
    ce_import_prices[order] = ce_price;
    return true;
}

bool Trader::receive_import_order(Order * order) {
    if (!order ||
        order->quantity <= 0 ||
        !order->customer ||
        !ce_import_prices.count(order)) {
        return false;
    }
    Logger::log(get_client_type(), id, "import_order_received",
        LogPair("product_id", order->product->id), LogPair("quantity", order->quantity));
    pending_import_orders.push_back(order);
    return true;
}

void Trader::initialize_plan_budget(Plan * plan) {
    Order * order = plan->order;
    plan->raw_materials_budget = export_input_costs.count(order)
        ? export_input_costs.at(order)
        : ce_import_prices.at(order) * order->quantity / get_melt();
    plan->labor_budget = predict_labor_hours(order, plan->workers);
    plan->machinery_budget = 0.0;
    plan->quantity_remaining = order->quantity;
    plan->debt = plan->raw_materials_budget + plan->labor_budget;
}

void Trader::adjust_quantity_for_deadline(Plan * plan) {
    // Accepted trade orders must be fulfilled in full.
}

bool Trader::reserve_plan_inputs(Plan * plan) {
    Order * order = plan->order;
    if (export_input_costs.count(order)) {
        if (!remove_input_from_inventory(order->product, order->quantity,
                plan->inventory)) {
            return false;
        }
    } else {
        double cash_cost = ce_import_prices.at(order) * order->quantity;
        cash_balance -= cash_cost;
        account -= plan->raw_materials_budget;
        plan->inventory[order->product] = order->quantity;
    }
    for (Person * worker : plan->workers) {
        if (is_employed_here(worker)) {
            worker->set_plan(plan);
        }
    }
    return true;
}

void Trader::select_and_order_most_profitable_export() {
    // Do not place another export order while
    // an existing export order or plan is pending.
    if (!export_ce_prices.empty()) {
        return;
    }
    for (const std::pair<Product * const, std::unordered_set<Order *>>& entry : product_to_outbound_orders) {
        if (!entry.second.empty()) {
            return;
        }
    }
    double best_ce_price = 0.0;
    Product * best_product = select_most_profitable_export(best_ce_price);
    if (best_product) {
        order_export(best_product, best_ce_price);
    }
}

Product * Trader::select_most_profitable_export(double& best_ce_price) {
    Product * best_product = nullptr;
    double best_profit = 0.0;
    for (Product * product :
         Society::get_instance()->get_products()) {
        if (Society::get_instance()->
            get_suppliers(product).empty()) {
            continue;
        }
        double ce_price =
            get_ce_value(product);
        double trade_labor_cost =
            trade_labor_cost_per_unit(product);
        double profit =
            ce_price / get_melt()
            - product->price_per_unit
            - trade_labor_cost;
        if (profit > best_profit) {
            best_profit = profit;
            best_product = product;
            best_ce_price = ce_price;
        }
    }
    return best_product;
}

void Trader::order_export(Product * best_product, double best_ce_price) {
    double cash_shortfall =
        CASH_THRESHOLD - cash_balance;
    int quantity = static_cast<int>(
        std::ceil(
            (cash_shortfall / best_ce_price)
            * EXPORT_ORDER_MULTIPLIER
        )
    );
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

}

void Trader::receive_shipment(Plan * plan) {
    Order * order = plan->order;
    Product * product = order->product;
    int quantity = static_cast<int>(
        order->quantity - plan->quantity_remaining
    );
    std::unordered_map<Order *, double>::iterator entry = export_ce_prices.find(order);
    if (entry == export_ce_prices.end()) {
        Firm::receive_shipment(plan);
        return;
    }
    double ce_price = entry->second;
    double input_cost =
        product->price_per_unit * quantity;
    export_ce_prices.erase(entry);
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

}

void Trader::process_pending_import_orders() {
    for (std::vector<Order *>::iterator it = pending_import_orders.begin();
         it != pending_import_orders.end();) {
        Order * order = *it;
        double ce_price = ce_import_prices.at(order);
        double cash_cost =
            ce_price * order->quantity;
        if (cash_balance < cash_cost) {
            ++it;
            continue;
        }
        Plan * plan = draft_plan_for_order(order);
        if (!plan) {
            ++it;
            continue;
        }
        start_plan(plan);
        log_pursued_plan(plan);
        it = pending_import_orders.erase(it);
    }
}

void Trader::process_pending_export_orders() {
    for (std::vector<Order *>::iterator it = pending_export_orders.begin();
         it != pending_export_orders.end();) {
        Order * order = *it;
        Product * product = order->product;
        if (get_inventory_level(product) <
            order->quantity) {
            ++it;
            continue;
        }
        Plan * plan = draft_plan_for_order(order);
        if (!plan) {
            ++it;
            continue;
        }
        start_plan(plan);
        log_pursued_plan(plan);
        it = pending_export_orders.erase(it);
    }
}

void Trader::deliver_plan_output(Plan * plan) {
    Order * order = plan->order;
    int quantity = order->quantity;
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
    } else {
        // Import plan completed.
        // Deliver the imported goods to the customer.
        order->customer->receive_shipment(plan);
        ce_import_prices.erase(order);
    }
}

void Trader::settle_unused_plan_inputs(Plan * plan) {
    // Trade goods have been delivered or exported, not returned to stock.
    plan->inventory.clear();
}

void Trader::update_plan_price(Plan * plan) {
    // Trade does not change the domestic production price.
}

void Trader::on_time_step() {
    update_demands();
    // Execute existing import and export plans.
    move_plans_forward_one_step();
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
    Logger::log(get_client_type(), id, "cash_balance", LogPair("cash_balance", cash_balance));
    if (cash_balance < CASH_THRESHOLD) {
        select_and_order_most_profitable_export();
    }
}
double Trader::calculate_quantity_produced_from_worker_suitability(Plan * plan) {
    double labor_per_unit = plan->labor_budget / plan->order->quantity;
    return labor_per_unit > 0.0 ? plan->workers.size() / labor_per_unit : 0.0;
}

void Trader::get_step_inputs(Plan * plan, double quantity_produced,
        double portion_of_hour_worked,
        std::unordered_map<Product *, double>& needed_this_step) {
    // Finished goods are reserved at the start, not consumed as production inputs.
}

double Trader::estimate_labor_per_unit(Product * product) {
    return trade_labor_cost_per_unit(product);
}

