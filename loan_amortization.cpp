#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <string>
#include <sstream>
#include "json.hpp"

using json = nlohmann::json;

struct AmortizationEntry
{
     int monthNumber;
     std::string paymentDate; // Stores date format: YYYY-MM-DD
     double principalPaid;
     double interestPaid;
     double totalPayment;
     double endingBalance;
};

double calculateEMI(double principal, double annualRate, int tenureYears)
{
     double monthlyRate = annualRate / 12.0 / 100.0;
     int numberOfMonths = tenureYears * 12;

     if (monthlyRate == 0)
     {
          return principal / numberOfMonths;
     }

     return principal * monthlyRate * pow(1 + monthlyRate, numberOfMonths) /
            (pow(1 + monthlyRate, numberOfMonths) - 1);
}

// HELPER FUNCTION: Check if a year is a leap year
bool isLeapYear(int year)
{
     return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// HELPER FUNCTION: Get max days in a specific month
int getMaxDaysInMonth(int year, int month)
{
     static const int daysInMonth[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
     if (month == 2 && isLeapYear(year))
     {
          return 29;
     }
     return daysInMonth[month];
}

// NEW HELPER FUNCTION: Generates the exact "YYYY-MM-DD" string
std::string getExactPaymentDate(int startYear, int startMonth, int startDay, int monthsToAdd)
{
     int totalMonths = (startMonth - 1) + monthsToAdd;
     int targetYear = startYear + (totalMonths / 12);
     int targetMonth = (totalMonths % 12) + 1;

     // Clamp the day if it exceeds the maximum days of the target month
     // e.g., If loan started on Jan 31, the Feb payment safely clamps to Feb 28 or Feb 29
     int maxDays = getMaxDaysInMonth(targetYear, targetMonth);
     int targetDay = (startDay > maxDays) ? maxDays : startDay;

     std::stringstream ss;
     ss << targetYear << "-"
        << std::setw(2) << std::setfill('0') << targetMonth << "-"
        << std::setw(2) << std::setfill('0') << targetDay;
     return ss.str();
}

std::vector<AmortizationEntry> generateAmortizationSchedule(double principal, double annualRate, int tenureYears, double emi, int startYear, int startMonth, int startDay)
{
     std::vector<AmortizationEntry> schedule;
     double monthlyRate = annualRate / 12.0 / 100.0;
     int numberOfMonths = tenureYears * 12;
     double remainingBalance = principal;

     for (int i = 1; i <= numberOfMonths; ++i)
     {
          double interest = remainingBalance * monthlyRate;
          double principalComponent = emi - interest;

          if (i == numberOfMonths)
          {
               principalComponent = remainingBalance;
               remainingBalance = 0.0;
          }
          else
          {
               remainingBalance -= principalComponent;
          }

          // Calculate the exact target payment date
          std::string paymentDate = getExactPaymentDate(startYear, startMonth, startDay, i);

          schedule.push_back({i, paymentDate, principalComponent, interest, emi, remainingBalance});
     }

     return schedule;
}

json createJsonResponse(double emi, const std::vector<AmortizationEntry> &schedule)
{
     json response;
     response["monthlyEMI"] = round(emi * 100.0) / 100.0;

     json scheduleArray = json::array();
     for (const auto &entry : schedule)
     {
          json j_entry;
          j_entry["installmentNumber"] = entry.monthNumber;
          j_entry["paymentDate"] = entry.paymentDate;
          j_entry["principalPaid"] = round(entry.principalPaid * 100.0) / 100.0;
          j_entry["interestPaid"] = round(entry.interestPaid * 100.0) / 100.0;
          j_entry["totalPayment"] = round(entry.totalPayment * 100.0) / 100.0;
          j_entry["endingBalance"] = round(entry.endingBalance * 100.0) / 100.0;
          scheduleArray.push_back(j_entry);
     }

     response["amortizationSchedule"] = scheduleArray;
     return response;
}

int main()
{
     double principal;
     double annualRate;
     int tenureYears;
     int startYear, startMonth, startDay;

     std::cout << "-----------------------------------" << std::endl;
     std::cout << "Enter Loan Amount: ";
     std::cin >> principal;

     std::cout << "Enter Annual Interest Rate (%): ";
     std::cin >> annualRate;

     std::cout << "Enter Loan Tenure (in years): ";
     std::cin >> tenureYears;

     // Extended validation inputs for detailed date tracking
     std::cout << "Enter Loan Start Year (YYYY): ";
     std::cin >> startYear;
     std::cout << "Enter Loan Start Month (1-12): ";
     std::cin >> startMonth;
     std::cout << "Enter Loan Start Day (1-31): ";
     std::cin >> startDay;
     std::cout << "----------------------------------" << std::endl;

     // Basic initial checks for calendar validation
     if (principal <= 0 || annualRate < 0 || tenureYears <= 0 ||
         startMonth < 1 || startMonth > 12 || startYear < 1900 ||
         startDay < 1 || startDay > getMaxDaysInMonth(startYear, startMonth))
     {
          json errorResponse;
          errorResponse["error"] = "Invalid execution parameters. Check amounts, dates, and terms.";
          std::cerr << errorResponse.dump(4) << std::endl;
          return 1;
     }

     double emi = calculateEMI(principal, annualRate, tenureYears);
     std::vector<AmortizationEntry> schedule = generateAmortizationSchedule(principal, annualRate, tenureYears, emi, startYear, startMonth, startDay);

     json finalResponse = createJsonResponse(emi, schedule);

     std::string fileName = std::to_string(static_cast<long long>(principal)) + ".json";
     std::ofstream outputFile(fileName);

     if (outputFile.is_open())
     {
          outputFile << finalResponse.dump(4) << std::endl;
          outputFile.close();
          std::cout << "Success: Amortization schedule with precise dates saved to '" << fileName << "'." << std::endl;
     }
     else
     {
          std::cerr << "Error: IO stream failure while building " << fileName << std::endl;
          return 1;
     }

     return 0;
}