#pragma once
#include "services/engine_log.h"

struct DayRecord {
    std::string date;
    double qty = 0;
};

class PredictionEngine {
    DynamicArray<DayRecord> rawHistory;
    DynamicArray<DayRecord> preparedHistory;

    DynamicArray<DayRecord>& hist(const std::string& cat) {
        if (cat == "RAW") return rawHistory;
        if (cat == "PREPARED") return preparedHistory;
        throw std::invalid_argument("Unknown food category: " + cat);
    }

    // Index of the last fully completed day (today is still in progress)
    int completedCount(const DynamicArray<DayRecord>& h) const {
        int n = h.size();
        if (n > 0 && h[n - 1].date == fmtDate(nowTs())) n--;
        return n;
    }

public:
    void recordDailyWaste(const std::string& cat, const std::string& date, double qty, bool quiet = false) {
        DynamicArray<DayRecord>& h = hist(cat);
        if (h.size() > 0 && h[h.size() - 1].date == date) h[h.size() - 1].qty += qty;
        else h.push(DayRecord{date, qty});
        if (!quiet)
            engineLog().add("DynamicArray", cat + " history[" + date + "] += " + num(qty) + " (" +
                            std::to_string(h.size()) + " days stored)");
    }

    double predictNextDay(const std::string& cat, int N = 7) {
        DynamicArray<DayRecord>& h = hist(cat);
        int n = completedCount(h);
        if (n == 0) return 0;
        int start = n - N < 0 ? 0 : n - N;
        double sum = 0;
        for (int i = start; i < n; i++) sum += h[i].qty;
        return sum / (n - start);
    }

    // Back-test: for each past day, what would the moving average have predicted?
    json backtest(const std::string& cat, int N, double& accuracyOut) {
        DynamicArray<DayRecord>& h = hist(cat);
        int n = completedCount(h);
        json rows = json::array();
        double apeSum = 0;
        int count = 0;
        for (int i = N; i < n; i++) {
            double s = 0;
            for (int k = i - N; k < i; k++) s += h[k].qty;
            double pred = s / N;
            double actual = h[i].qty;
            rows.push_back({{"date", h[i].date}, {"actual", round2(actual)}, {"predicted", round2(pred)}});
            if (actual > 0) { apeSum += std::fabs(actual - pred) / actual; count++; }
        }
        accuracyOut = count ? std::max(0.0, 100.0 * (1.0 - apeSum / count)) : 0;
        return rows;
    }

    json toJson(int N = 7) {
        json out = json::object();
        out["today"] = fmtDate(nowTs());
        for (std::string cat : {"RAW", "PREPARED"}) {
            DynamicArray<DayRecord>& h = hist(cat);
            json histArr = json::array();
            int from = h.size() - 14 < 0 ? 0 : h.size() - 14;
            for (int i = from; i < h.size(); i++) histArr.push_back({{"date", h[i].date}, {"qty", round2(h[i].qty)}});
            double acc = 0;
            json bt = backtest(cat, N, acc);
            double today = (h.size() > 0 && h[h.size() - 1].date == fmtDate(nowTs())) ? h[h.size() - 1].qty : 0;
            out[cat] = {{"history", histArr}, {"predictedNextDay", round2(predictNextDay(cat, N))},
                        {"window", N}, {"accuracy", round2(acc)}, {"backtest", bt},
                        {"todaySoFar", round2(today)}};
        }
        return out;
    }

    template <typename F>
    void forEachRecord(F f) {
        for (int i = 0; i < rawHistory.size(); i++) f("RAW", rawHistory[i]);
        for (int i = 0; i < preparedHistory.size(); i++) f("PREPARED", preparedHistory[i]);
    }
    int daysStored() const { return rawHistory.size() + preparedHistory.size(); }
};
