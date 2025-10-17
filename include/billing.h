#ifndef BILLING_H
#define BILLING_H

#include <vector>
#include <Arduino.h>

struct BillingRecord {
    String deviceMac;
    unsigned long startTime;
    unsigned long duration;
    float cost;
};

extern std::vector<BillingRecord> billingRecords;

void initBilling();
void updateBilling();
void saveBillingData(String deviceMac);
void loadBillingData();
float calculateCost(unsigned long duration);

#endif // BILLING_H
