/* 
Name: Unit_Converter
Author: Cyril
Date: 16.12.16
*/
#define _USE_MATH_DEFINES
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../include/Unit_Converter.h"
 
// Functions
double cm_to_inches(double cm) {
    return cm / 2.54;
}
double kg_to_lbs(double kg) {
    return kg * 2.204;
}
double Celsius_to_Fahrenheit(double c) {
    return c * (9/5) + 32;
}
double mm_to_inches(double mm) {
    return mm / 25.4;
}
double meters_to_feet(double m) {
    return m * 3.28084;
}
double km_to_miles(double km) {
    return km / 1.609344;
}
double cm_to_feet(double cm) {
    return cm / 30.48;
}
double grams_to_ounces(double g) {
    return g / 28.3495;
} 
double inches_to_feet(double in) {
    return in / 12;
}
double liters_to_gallons(double l) {
    return l / 3.7854;
}
double pounds_to_ounces(double lbs) {
    return lbs * 16;
}
double mph_to_kph(double mph) {
    return mph * 1.609;
}
double acres_to_square_feet(double ac) {
    return ac * 43560;
}
double radians_to_degrees(double rd) {
    return rd * (180/M_PI);
}
double hp_to_kw(double hp) {
    return hp * 0.73549875;
}
double meters_to_yards(double m) {
    return m / (0.0254 * 12 * 3);
}
double mL_to_cups(double mL) {
    return mL / 236.588;
}


double inches_to_cm(double in) {
    return in * 2.54;
}
double lbs_to_kg(double lbs) {
    return lbs / 2.204;
}
double Fahrenheit_to_Celsius(double Fahr) {
    return (Fahr + (-32)) * 5/9;
}
double inches_to_mm(double in) {
    return in * 25.4;
}
double feet_to_meters(double ft) {
    return ft / 3.28084;
}
double miles_to_km(double miles) {
    return miles * 1.609344;
}
double feet_to_cm(double ft) {
    return ft * 30.48;
}
double ounces_to_grams(double ounces) {
    return ounces * 28.3495;
} 
double feet_to_inches(double ft) {
    return ft * 12;
}
double gallons_to_liters(double gl) {
    return gl * 3.7854;
}
double ounces_to_pounds(double ounces) {
    return ounces / 16;
}
double kph_to_mph(double kph) {
    return kph / 1.609;
}
double square_feet_to_acres(double sft) {
    return sft / 43560;
}
double degrees_to_radians(double dg) {
    return dg * (M_PI/180);
}
double kw_to_hp(double kw) {
    return kw / 0.73549875;
}
double yards_to_meters(double yards) {
    return yards * (0.0254 * 12 * 3);
}
double cups_to_mL(double cups) {
    return cups * 236.588;
}


void unit_converter(void) {

    // Array of all conversions
    char conversion[100][100] = {
    "cm to inches",
    "kg to lbs",
    "Celsius to Fahrenheit",
    "mm to inches",
    "meters to feet",
    "km to miles",
    "cm to feet",
    "grams to ounces",
    "inches to feet",
    "liters to gallons",
    "pounds to ounces",
    "mph to kph",
    "acres to square feet",
    "radians to degrees",
    "hp to kw",
    "meters to yards",
    "mL to cups",
    "inches to cm",
    "lbs to kg",
    "Fahrenheit to Celsius",
    "inches to mm",
    "feet to meters",
    "miles to km",
    "feet to cm",
    "ounces to grams",
    "feet to inches",
    "gallons to liters",
    "ounces to pounds",
    "kph to mph",
    "square feet to acres",
    "degrees to radians",
    "kw to hp",
    "yards to meters",
    "cups to mL"};

// Making an array of pointers to the functions
double (*operations[100])(double) = {
    cm_to_inches, 
    kg_to_lbs,
    Celsius_to_Fahrenheit,
    mm_to_inches,
    meters_to_feet,
    km_to_miles,
    cm_to_feet,
    grams_to_ounces,
    inches_to_feet,
    liters_to_gallons,
    pounds_to_ounces,
    mph_to_kph,
    acres_to_square_feet,
    radians_to_degrees,
    hp_to_kw,
    meters_to_yards,
    mL_to_cups,
    inches_to_cm,
    lbs_to_kg,
    Fahrenheit_to_Celsius,
    inches_to_mm,
    feet_to_meters,
    miles_to_km,
    feet_to_cm,
    ounces_to_grams,
    feet_to_inches,
    gallons_to_liters,
    ounces_to_pounds,
    kph_to_mph,
    square_feet_to_acres,
    degrees_to_radians,
    kw_to_hp,
    yards_to_meters,
    cups_to_mL 
    };

    
    // List of possible conversions
    printf("\nList of possible conversions:\n\n");
        for(int i = 0; i < 17; i++) {
                printf("%s\n%s\n\n", conversion[i],conversion[i+17]);
            }

    // Entry "unit_x to unit_y"
    printf("Units to convert: ");
    char entry[100];
    scanf("%99[^\n]s", &entry[0]);
    
    // Entry of number
    printf("Number (without unit): ");
    double number;
    scanf("%lf", &number);

    
   
    // Determinig which function to use
    for (int i = 0; i < sizeof(conversion) + 1; i++) {
        if (strcmp(entry,conversion[i]) == 0) {
            double result = operations[i](number);
            printf("Result: %lf\n", result);
            return 0;
            }
        
        }
    return 0;
    }