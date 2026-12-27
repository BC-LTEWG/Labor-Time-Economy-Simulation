#pragma once

class Firm;
struct Product;

struct Order {
    enum OrderStatus {
        kOrderRequested,
        kOrderRejected,
        kOrderInProgress,
        kOrderFinished
    };
    Product * product;
    int quantity;
    Firm * customer;
    double requested_turnaround_time;
	double predicted_turnaround_time;
    OrderStatus status;

    Order(
            Product * product,
            int quantity,
            Firm * customer,
            double requested_turnaround_time
         );
};


