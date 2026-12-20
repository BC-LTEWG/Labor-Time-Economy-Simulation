# Trader

The `Trader` is a firm in the labor-time economy (LTE) that imports goodes from the capitalist economy (CE) if they are not immediately available from local suppliers within the LTE. 
It affords such imports by exporting goods and machines to the CE in return for cash. 

**When a firm needs an input, domestic suppliers get priority.** With trade enabled, a firm considers
importing an input only if no domestic producer can fill the order immediately.
The Trader accepts the order only if the converted CE price plus trade labor
is at or below the domestic price. Normally, the Trader has enough cash on hand to pay for any import order that it accepts. In the unlikely case that it does not, as the code currently stands, the import order remains pending until the Trader has earned sufficient cash from exports. 

## Run the simulation

Trade is **off by default**. Include `--enable-trade` in the sim command flags to enable trade between the LTE and the CE.
Without it, firms do not have the option of importing an input they need, and may have to wait for a supplier within the LTE to become available.

## How the Trader compares prices

The Trader divides the CE price by the monetary expression of labor time
(MELT) to convert cash into labor hours. By default, the converted price
varies randomly by up to 30% above or below the domestic price. Trading one
unit requires labor equal to 20% of its domestic price, which is similar to the labor 
cost of distributing goods in the distributor. 

With the default trade labor cost multiplier, an import passes the price
check if the converted CE price is **80% or less** of the domestic price.
An export is profitable only if the converted CE price **exceeds 120%** of
the domestic price.

The CE price stays fixed for each order, even if the domestic price changes.

## Imports

Producers and distributors order inputs to replenish their inventories
or to obtain missing inputs needed to start or continue a plan.

The requesting firm first seeks domestic suppliers. If the best domestic
offer covers only part of the requested quantity, the firm accepts that
quantity without immediately importing the remainder.

The Trader accepts an import order only when no domestic producer offers
to supply the input and the converted CE price plus trade labor cost
does not exceed the domestic price.

The Trader queues the accepted order until it has sufficient cash to
purchase the entire quantity and can assign at least one worker to the
plan. When the plan starts, the Trader purchases the goods from the CE
at the quoted CE price.

Upon completion of the plan, the Trader delivers the goods to the
requesting firm, which pays the Trader in labor credits at the domestic
price in effect at delivery.

## Exports

The Trader starts with zero cash. When its cash balance is below the
threshold (500 by default) and no export is pending, it considers
exporting goods and machines with domestic suppliers.

The Trader calculates the profit per unit by subtracting the domestic
price and trade labor cost from the converted CE price. It selects the
product with the highest positive profit per unit. If no product is
profitable, the Trader waits.

By default, the Trader orders enough units to generate 20% more revenue
than the cash needed to reach the threshold, rounding up to the nearest
whole unit.

Upon delivery, the Trader pays the producer in labor credits at the
current domestic price and starts an export plan for the quantity
received once at least one worker is available. Upon completion of the
plan, the Trader collects the revenue at the quoted CE price and adds
it to its cash balance.

## Work and accounting

The Trader checks pending imports before pending exports each hour. A plan
can start outside working hours, but workers make progress only during
scheduled hours.

At the start of each plan, the Trader reserves the goods as follows.

- **Imports:** The Trader purchases the entire quantity from the CE and
  assigns it to the plan.
- **Exports:** The Trader removes the entire quantity from its existing
  inventory and assigns it to the plan.

Completing either plan requires only labor. No additional raw materials
or machinery are consumed.

The number of units processed per working hour equals the number of
assigned workers divided by the labor hours required to trade one unit. 
Both export and import plans proceed the same way as all other `Firm` plans.

The Trader tracks CE cash and domestic labor credits separately. Each plan
budgets the purchase cost and trade labor in labor hours. Payments reduce the
plan's debt, and workers receive credit for the time they work. Trade plans
do not directly change domestic prices.

## Code and settings

`src/Firm.cpp` handles domestic orders, import requests, and the common
functions used by all firms to start, advance, and complete plans. 
`src/Trader.cpp` implements trade decisions, import and export queues,
trade labor calculations, and payments.
`src/Society.cpp` creates the Trader when trade is enabled and calls its
`on_time_step()` function each simulation hour.

The model defaults in `header/Constants.h` are `MELT` (1.0),
`CE_PRICE_VARIATION` (0.3), `TRADE_LABOR_COST_MULT` (0.2),
`CASH_THRESHOLD` (500), and `EXPORT_ORDER_MULTIPLIER` (1.2).
