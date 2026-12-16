/*
Name: Unit_Converter.h
Author: Cyril
Date: 16.12.16
*/

#ifndef UNIT_CONVERTER_H
#define UNIT_CONVERTER_H

// Main entry point for the unit converter module
void unit_converter(void);

// Metric / SI to Imperial / Customary
double cm_to_inches(double cm);
double kg_to_lbs(double kg);
double Celsius_to_Fahrenheit(double c);
double mm_to_inches(double mm);
double meters_to_feet(double m);
double km_to_miles(double km);
double cm_to_feet(double cm);
double grams_to_ounces(double g);
double inches_to_feet(double in);
double liters_to_gallons(double l);
double pounds_to_ounces(double lbs);
double mph_to_kph(double mph);
double acres_to_square_feet(double ac);
double radians_to_degrees(double rd);
double hp_to_kw(double hp);
double meters_to_yards(double m);
double mL_to_cups(double mL);

// Imperial / Customary to Metric / SI
double inches_to_cm(double in);
double lbs_to_kg(double lbs);
double Fahrenheit_to_Celsius(double Fahr);
double inches_to_mm(double in);
double feet_to_meters(double ft);
double miles_to_km(double miles);
double feet_to_cm(double ft);
double ounces_to_grams(double ounces);
double feet_to_inches(double ft);
double gallons_to_liters(double gl);
double ounces_to_pounds(double ounces);
double kph_to_mph(double kph);
double square_feet_to_acres(double sft);
double degrees_to_radians(double dg);
double kw_to_hp(double kw);
double yards_to_meters(double yards);
double cups_to_mL(double cups);

#endif // UNIT_CONVERTER_H
