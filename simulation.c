#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SMALL 1e-6

// ===================== Standard C input functions =====================

#define INPUT_BUFFER_SIZE 256

// Read one complete input line, preserving the order used by files and the GUI.
// Return 0 for an overlong line so the caller can ask for the value again.
// Stop on EOF or a read error instead of waiting forever for missing input.
static int read_input_line(const char *prompt, char *line, size_t size)
{
    fputs(prompt, stdout);
    fflush(stdout);

    if (fgets(line, (int) size, stdin) == NULL) {
        fprintf(stderr, "\nInput ended or could not be read: %s\n", prompt);
        exit(EXIT_FAILURE);
    }

    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        int ch;
        do {
            ch = getchar();
        } while (ch != '\n' && ch != EOF);

        fprintf(stderr, "Input is too long. Enter one number per line.\n");
        return 0;
    }

    return 1;
}

// Check that no characters other than whitespace follow the number.
static int only_whitespace(const char *text)
{
    while (*text != '\0') {
        if (!isspace((unsigned char) *text)) {
            return 0;
        }
        text++;
    }
    return 1;
}

// Replacement for the CS50 integer input function.
static int get_int(const char *prompt)
{
    char line[INPUT_BUFFER_SIZE];

    for (;;) {
        if (!read_input_line(prompt, line, sizeof line)) {
            continue;
        }

        char *end;
        errno = 0;
        long value = strtol(line, &end, 10);

        if (end != line && errno == 0 &&
            value >= INT_MIN && value <= INT_MAX &&
            only_whitespace(end)) {
            return (int) value;
        }

        fprintf(stderr, "Invalid integer. Please try again.\n");
    }
}

// Replacement for the CS50 floating-point input function.
static double get_double(const char *prompt)
{
    char line[INPUT_BUFFER_SIZE];

    for (;;) {
        if (!read_input_line(prompt, line, sizeof line)) {
            continue;
        }

        char *end;
        errno = 0;
        double value = strtod(line, &end);

        if (end != line && errno == 0 && isfinite(value) &&
            only_whitespace(end)) {
            return value;
        }

        fprintf(stderr, "Invalid number. Please try again.\n");
    }
}

// ===================== Functions =====================

double convert_to_seconds(double day)
{
    return day * 24.0 * 60.0 * 60.0;
}

double Convert_to_Kelvin(double T)
{
    return T + 273.15;
}

double raily_number(double g, double beta, double diff, double L, double nu, double pr)
{
    return ((g * beta * diff * pow(L, 3.0)) / pow(nu, 2.0)) * pr;
}

double NU_number_vertical(double raily, double prandtl)
{
    double a = pow(0.492 / prandtl, 9.0 / 16.0);
    double b = 0.825 + (0.387 * pow(raily, 1.0 / 6.0) / pow(1.0 + a, 8.0 / 27.0));
    return pow(b, 2.0);
}

double NU_number_horizontal_n(double raily)
{
    if (raily <= pow(10.0, 4.0)) {
        return 1.0;
    }
    else if (raily <= pow(10.0, 7.0)) {
        return 0.54 * pow(raily, 1.0 / 4.0);
    }
    else {
        return 0.15 * pow(raily, 1.0 / 3.0);
    }
}

double Reynolds(double speed, double length, double nu)
{
    return (speed * length) / nu;
}

double NU_forced_horizontal(double Re, double Pr)
{
    double C;
    double m;

    if (Re < 5.0 * pow(10.0, 5.0)) {
        C = 0.664;
        m = 0.5;
    }
    else {
        C = 0.037;
        m = 0.8;
    }

    return C * pow(Re, m) * pow(Pr, 1.0 / 3.0);
}

double NU_forced_vertical(double Re, double Pr)
{
    return 0.3 +
           (((0.62 * pow(Re, 0.5) * pow(Pr, 1.0 / 3.0)) /
             pow((1.0 + pow((0.4 / Pr), 2.0 / 3.0)), 0.25)) *
            pow(1.0 + pow(Re / 282000.0, 5.0 / 8.0), 4.0 / 5.0));
}

// ===================== Air property functions =====================

double k_air_finder(double T_K)
{
    return 8.0 * pow(10.0, -5.0) * T_K + 0.0029;
}

double rho_air_finder(double T_K)
{
    return (-0.004 * T_K) + 2.3984;
}

double Mu_air_finder(double T_K)
{
    return (5.0 * pow(10.0, -8.0) * T_K) + (4.0 * pow(10.0, -6.0));
}

double Nu_air_finder(double Mu, double rho)
{
    return Mu / rho;
}

double cp_air_finder(double T_K)
{
    return (0.0508 * T_K) + 990.02;
}

double pr_air_finder(double T_K)
{
    return (-0.0002 * T_K) + 0.7772;
}

// ===================== Main =====================

int main(void)
{
    // ===================== Situation specs =====================

    int Sun_exists = get_int("Include Sun (1=Yes / 0=No): ");
    if (Sun_exists != 0 && Sun_exists != 1) {
        printf("Invalid sun input. Use 1 for yes or 0 for no.\n");
        return 1;
    }

    double days = get_double("days: ");
    double T_amb1 = get_double("temperature ambient on first day: ");
    double T_amb2 = get_double("temperature ambient on last day: ");

    double Epsilon = 0.001;
    double g = 9.81;

    int total_time = (int) convert_to_seconds(days);
    if (total_time <= 0) {
        printf("Invalid simulation time.\n");
        return 1;
    }

    // ===================== Choose tank =====================

    printf(
        "1. 35000 m3 storage\n"
        "2. 20000 m3 storage\n"
        "3. 15000 m3 storage\n"
    );

    int tank_number = get_int("choose tank: ");

    while (tank_number < 1 || tank_number > 3) {
        printf(
            "1. 35000 m3 storage\n"
            "2. 20000 m3 storage\n"
            "3. 15000 m3 storage\n"
        );
        tank_number = get_int("choose tank: ");
    }

    FILE *file = NULL;

    if (tank_number == 1) {
        file = fopen("tank1.txt", "r");
    }
    else if (tank_number == 2) {
        file = fopen("tank2.txt", "r");
    }
    else if (tank_number == 3) {
        file = fopen("tank3.txt", "r");
    }

    if (file == NULL) {
        printf("could not open file\n");
        return 1;
    }

    // ===================== Tank body specs =====================

    int course_number;
    fscanf(file, "%d", &course_number);

    double course_height[course_number];

    for (int i = 0; i < course_number; i++) {
        fscanf(file, "%lf", &course_height[i]);
    }

    double H_body = 0.0;
    for (int i = 0; i < course_number; i++) {
        H_body += course_height[i];
    }

    double d;
    fscanf(file, "%lf", &d);

    double P_base = M_PI * d;
    double A_base = M_PI * pow(d / 2.0, 2.0);

    double k_steel;
    fscanf(file, "%lf", &k_steel);

    double rho_steel;
    fscanf(file, "%lf", &rho_steel);

    double cp_steel;
    fscanf(file, "%lf", &cp_steel);

    double steel_thermal_diffusivity = k_steel / (rho_steel * cp_steel);

    double delta_body[course_number];
    for (int i = 0; i < course_number; i++) {
        fscanf(file, "%lf", &delta_body[i]);
    }

    double R_body[course_number];
    for (int i = 0; i < course_number; i++) {
        R_body[i] = delta_body[i] / k_steel;
    }

    double alpha_steel;
    fscanf(file, "%lf", &alpha_steel);

    // ===================== Roof specs =====================

    double roof_slope;
    fscanf(file, "%lf", &roof_slope);

    double roof_slope_radians = roof_slope * M_PI / 180.0;
    double H_roof = tan(roof_slope_radians) * (d / 2.0);
    double s = sqrt(pow(d / 2.0, 2.0) + pow(H_roof, 2.0));
    double A_roof = M_PI * d * s / 2.0;
    double V_roof_vapor = (1.0 / 3.0) * A_base * H_roof;

    double delta_roof;
    fscanf(file, "%lf", &delta_roof);

    double R_roof = delta_roof / k_steel;

    // ===================== Base specs =====================

    double delta_base;
    fscanf(file, "%lf", &delta_base);

    double R_base_steel = delta_base / k_steel;

    double T_ground;
    fscanf(file, "%lf", &T_ground);

    double delta_concrete;
    fscanf(file, "%lf", &delta_concrete);

    double k_concrete;
    fscanf(file, "%lf", &k_concrete);

    double R_concrete = delta_concrete / k_concrete;
    double Le = A_base / P_base;

    // These are read because they exist in tank file.
    int course_2m;
    fscanf(file, "%d", &course_2m);

    int course_1_5m;
    fscanf(file, "%d", &course_1_5m);

    fclose(file);

    // ===================== Fuel specs =====================
    double fuel_energy_drop = 0.0;
    double fuel_mass = 0.0;

    double T_fuel = get_double("fuel's temperature: ");
    double T_fuel_initial = T_fuel;

    double H_fuel = get_double("fuel's height: ");

    if (H_fuel <= SMALL || H_fuel > H_body + SMALL) {
        printf("Invalid fuel height.\n");
        return 1;
    }

    double V_fuel = A_base * H_fuel;

    double rho_fuel = get_double("fuel's density: ");
    double mu_fuel = get_double("fuel's dynamic viscosity (Mu): ");
    double cp_fuel = get_double("fuel's specific heat capacity (cp): ");
    double k_fuel = get_double("fuel's thermal conductivity (k): ");
    double beta_fuel = get_double("fuel's coefficient of volume expansion (beta): ");

    if (rho_fuel <= 0.0 || mu_fuel <= 0.0 || cp_fuel <= 0.0 ||
        k_fuel <= 0.0 || beta_fuel <= 0.0) {
        printf("Invalid fuel properties.\n");
        return 1;
    }

    double nu_fuel = mu_fuel / rho_fuel;
    double pr_fuel = (cp_fuel * mu_fuel) / k_fuel;

    double T_fuel_final = T_fuel;

    // ===================== Determine fuel/vapor courses =====================

    int course_fuel = 0;
    double H_remain = 0.0;

    double filled_height = 0.0;

    for (int i = 0; i < course_number; i++) {
        double next_height = filled_height + course_height[i];

        if (next_height <= H_fuel + SMALL) {
            course_fuel++;
            filled_height = next_height;
        }
        else {
            double partial_height = H_fuel - filled_height;

            if (partial_height > SMALL) {
                course_fuel++;
                H_remain = partial_height;
            }

            break;
        }
    }

    if (fabs(H_fuel - H_body) < SMALL) {
        course_fuel = course_number;
        H_remain = 0.0;
    }

    int body_vapor_exists = (H_body - H_fuel > SMALL);
    int roof_vapor_exists = (V_roof_vapor > SMALL);

    int course_vapor = course_number - course_fuel;

    if (H_remain > SMALL) {
        course_vapor += 1;
    }

    if (!body_vapor_exists) {
        course_vapor = 0;
    }

    double H_remain_vapor = 0.0;

    if (H_remain > SMALL && body_vapor_exists) {
        H_remain_vapor = course_height[course_fuel - 1] - H_remain;
    }

    double H_body_vapor = H_body - H_fuel;
    double V_body_vapor = A_base * H_body_vapor;

    // ===================== Fuel side areas =====================

    double A_side_fuel_course[course_fuel];

    for (int i = 0; i < course_fuel; i++) {
        A_side_fuel_course[i] = course_height[i] * d;
    }

    if (H_remain > SMALL) {
        A_side_fuel_course[course_fuel - 1] = H_remain * d;
    }

    // ===================== Vapor side areas =====================

    double A_side_vapor_body[course_number];

    for (int i = 0; i < course_number; i++) {
        A_side_vapor_body[i] = 0.0;
    }

    for (int i = 0; i < course_vapor; i++) {
        int j = course_number - (i + 1);
        A_side_vapor_body[i] = course_height[j] * d;
    }

    if (H_remain > SMALL && course_vapor > 0) {
        A_side_vapor_body[course_vapor - 1] = H_remain_vapor * d;
    }

    // ===================== Vapor initial specs =====================

    double T_body_vapor = T_fuel;
    double T_roof_vapor = T_fuel;

    double rho_body_vapor[course_number];
    double k_body_vapor[course_number];
    double Mu_body_vapor[course_number];
    double Nu_body_vapor[course_number];
    double pr_body_vapor[course_number];
    double beta_body_vapor[course_number];

    double T_body_vapor_K = Convert_to_Kelvin(T_body_vapor);

    for (int i = 0; i < course_vapor; i++) {
        k_body_vapor[i] = k_air_finder(T_body_vapor_K);
        rho_body_vapor[i] = rho_air_finder(T_body_vapor_K);
        Mu_body_vapor[i] = Mu_air_finder(T_body_vapor_K);
        Nu_body_vapor[i] = Nu_air_finder(Mu_body_vapor[i], rho_body_vapor[i]);
        pr_body_vapor[i] = pr_air_finder(T_body_vapor_K);
        beta_body_vapor[i] = 1.0 / T_body_vapor_K;
    }

    // ===================== Radiation specs =====================

    double G_sun = 0.0;
    int Sun_UP = 0;
    int Days_Sun_UP = 0;
    double sun_seconds = 0.0;

    double Q_solar_body_fuel[course_fuel];
    double Q_solar_body_vapor[course_number];

    for (int i = 0; i < course_fuel; i++) {
        Q_solar_body_fuel[i] = 0.0;
    }

    for (int i = 0; i < course_number; i++) {
        Q_solar_body_vapor[i] = 0.0;
    }

    double Q_solar_roof = 0.0;
    double Q_solar = 0.0;

    if (Sun_exists == 1) {
        G_sun = get_double("Solar irradiance: ");
        Sun_UP = get_int("How many hours is Sun Up per day: ");
        Days_Sun_UP = get_int("How many days is Sun up: ");

        if (G_sun < 0.0 || Sun_UP <= 0 || Sun_UP > 24 || Days_Sun_UP < 0) {
            printf("Invalid solar inputs.\n");
            return 1;
        }

        sun_seconds = Sun_UP * 3600.0;
    }

    // ===================== Wind specs =====================

    int wind = get_int("do we have wind? (yes = 1, No = 0): ");
    if (wind != 0 && wind != 1) {
        printf("Invalid wind input. Use 1 for yes or 0 for no.\n");
        return 1;
    }

    double Wind_speed = 0.0;
    double Wind_Speed_second = 0.0;
    double Windy_hours = 0.0;
    double Windy_seconds = 0.0;

    if (wind == 1) {
        Wind_speed = get_double("Wind's Speed (km/hr): ");
        Wind_Speed_second = Wind_speed * 1000.0 / 3600.0;

        Windy_hours = get_double("How many windy hours per day: ");

        if (Wind_speed < 0.0 || Windy_hours < 0.0 || Windy_hours > 24.0) {
            printf("Invalid wind inputs.\n");
            return 1;
        }

        Windy_seconds = Windy_hours * 3600.0;
    }

    // ===================== Iteration guesses =====================

    double h_fuel = 100.0;
    double h_out_lower = 10.0;

    double h_vapor = 5.0;
    double h_roof_out = 10.0;

    double h_fuel_base = 50.0;

    double h_inside_body_vapor_guess = 5.0;
    double h_out_upper_guess = 10.0;

    double Q_total_fuel = 0.0;
    double Q_total_body_vapor = 0.0;
    double Q_total_roof_vapor = 0.0;

    // ===================== Energy counters =====================

    double E_solar_total = 0.0;
    double E_body_fuel_loss_total = 0.0;
    double E_body_vapor_loss_total = 0.0;
    double E_base_loss_total = 0.0;
    double E_roof_loss_total = 0.0;

    double E_fuel_net_total = 0.0;
    double E_body_vapor_net_total = 0.0;
    double E_roof_vapor_net_total = 0.0;

    // ===================== Time loop =====================

    const double dt = 1.0;

    for (int time = 1; time <= total_time; time++) {

        double time_ratio = (double) time / (double) total_time;
        double T_infinite = T_amb1 + (T_amb2 - T_amb1) * time_ratio;

        int current_day = (time - 1) / 86400 + 1;
        double second_counter = fmod((double)(time - 1), 86400.0) + 1.0;

        int sun_active = 0;
        int wind_active = 0;

        if (Sun_exists == 1 &&
            current_day <= Days_Sun_UP &&
            second_counter <= sun_seconds) {
            sun_active = 1;
        }

        if (wind == 1 &&
            second_counter >= 86400.0 - Windy_seconds) {
            wind_active = 1;
        }

        // ===================== Solar calculation =====================

        for (int m = 0; m < course_fuel; m++) {
            Q_solar_body_fuel[m] = 0.0;
        }

        for (int m = 0; m < course_vapor; m++) {
            Q_solar_body_vapor[m] = 0.0;
        }

        Q_solar_roof = 0.0;

        double solar_theta = 0.0;
        double Ld_solar = 0.0;

        if (sun_active == 1) {
            solar_theta = M_PI * second_counter / sun_seconds;

            // Heat spreading in steel is estimated only during the sunny part of the current day.
            // This is thermal diffusion, not physical expansion of the tank diameter.
            double sun_time_counter = second_counter;
            if (sun_time_counter > sun_seconds) {
                sun_time_counter = sun_seconds;
            }
            Ld_solar = sqrt(steel_thermal_diffusivity * sun_time_counter);

            for (int m = 0; m < course_fuel; m++) {
                double A_projection_body_fuel = A_side_fuel_course[m] * fabs(cos(solar_theta));
                Q_solar_body_fuel[m] = alpha_steel * G_sun * A_projection_body_fuel;
            }

            for (int m = 0; m < course_vapor; m++) {
                double A_projection_body_vapor = A_side_vapor_body[m] * fabs(cos(solar_theta));
                Q_solar_body_vapor[m] = alpha_steel * G_sun * A_projection_body_vapor;
            }

            double A_projection_roof = A_roof * fabs(sin(solar_theta));
            Q_solar_roof = alpha_steel * G_sun * A_projection_roof;
        }

        // ===================== Effective solar areas =====================

        double A_effective_fuel[course_fuel];

        for (int m = 0; m < course_fuel; m++) {
            double L_fuel_course = course_height[m];

            if (H_remain > SMALL && m == course_fuel - 1) {
                L_fuel_course = H_remain;
            }

            double effective_width = d;

            if (sun_active == 1) {
                double projected_width = d * fabs(cos(solar_theta));
                effective_width = projected_width + 2.0 * Ld_solar;

                if (effective_width > d) {
                    effective_width = d;
                }
                if (effective_width < SMALL) {
                    effective_width = SMALL;
                }
            }

            A_effective_fuel[m] = L_fuel_course * effective_width;
        }

        double A_effective_vapor_body[course_number];

        for (int m = 0; m < course_number; m++) {
            A_effective_vapor_body[m] = 0.0;
        }

        for (int m = 0; m < course_vapor; m++) {
            int j = course_number - (m + 1);

            double L_vapor_course = course_height[j];

            if (H_remain > SMALL && m == course_vapor - 1) {
                L_vapor_course = H_remain_vapor;
            }

            double effective_width = d;

            if (sun_active == 1) {
                double projected_width = d * fabs(cos(solar_theta));
                effective_width = projected_width + 2.0 * Ld_solar;

                if (effective_width > d) {
                    effective_width = d;
                }
                if (effective_width < SMALL) {
                    effective_width = SMALL;
                }
            }

            A_effective_vapor_body[m] = L_vapor_course * effective_width;
        }

        // ===================== Initial guesses for this time step =====================

        double h_fuel_old[course_fuel];
        double h_out_lower_old[course_fuel];

        for (int m = 0; m < course_fuel; m++) {
            h_fuel_old[m] = h_fuel;
            h_out_lower_old[m] = h_out_lower;
        }

        double h_inside_body_vapor_old[course_number];
        double h_out_upper_old[course_number];

        for (int m = 0; m < course_vapor; m++) {
            h_inside_body_vapor_old[m] = h_inside_body_vapor_guess;
            h_out_upper_old[m] = h_out_upper_guess;
        }

        double h_vapor_old = h_vapor;
        double h_outroof_old = h_roof_out;
        double h_fuel_base_old = h_fuel_base;

        double h_fuel_new[course_fuel];
        double h_out_lower_new[course_fuel];

        for (int m = 0; m < course_fuel; m++) {
            h_fuel_new[m] = 0.0;
            h_out_lower_new[m] = 0.0;
        }

        double h_inside_body_vapor_new[course_number];
        double h_out_upper_new[course_number];

        for (int m = 0; m < course_number; m++) {
            h_inside_body_vapor_new[m] = 0.0;
            h_out_upper_new[m] = 0.0;
        }

        double h_vapor_new = 0.0;
        double h_outroof_new = 0.0;
        double h_fuel_base_new = 0.0;

        double T_fuel_base = T_fuel;

        // ===================== Body fuel convection iteration =====================

        int not_converged_body = 1;
        int iter_body = 1;

        while (not_converged_body) {

            if (iter_body > 1) {
                for (int m = 0; m < course_fuel; m++) {
                    h_fuel_old[m] = h_fuel_new[m];
                    h_out_lower_old[m] = h_out_lower_new[m];
                }
            }

            for (int m = 0; m < course_fuel; m++) {

                double L_fuel_course = course_height[m];

                if (H_remain > SMALL && m == course_fuel - 1) {
                    L_fuel_course = H_remain;
                }

                double R_total = 1.0 / h_fuel_old[m] + R_body[m] + 1.0 / h_out_lower_old[m];

                double q_solar = Q_solar_body_fuel[m] / A_effective_fuel[m];

                double heat_flux_body = (T_fuel - T_infinite - (q_solar / h_out_lower_old[m])) / R_total;

                double inside_body_temperature = T_fuel - (heat_flux_body / h_fuel_old[m]);
                double temperature_diff_inside = fabs(T_fuel - inside_body_temperature);

                double Ra_fuel = raily_number(g, beta_fuel, temperature_diff_inside,
                                               L_fuel_course, nu_fuel, pr_fuel);

                double Nu_fuel = NU_number_vertical(Ra_fuel, pr_fuel);

                h_fuel_new[m] = (Nu_fuel * k_fuel) / L_fuel_course;

                double heat_flux_body_out = heat_flux_body + q_solar;
                double outside_body_temperature = T_infinite + (heat_flux_body_out / h_out_lower_old[m]);

                double temperature_diff_outside = fabs(outside_body_temperature - T_infinite);
                double T_film_out = (outside_body_temperature + T_infinite) / 2.0;
                double T_film_out_K = Convert_to_Kelvin(T_film_out);

                double k_air = k_air_finder(T_film_out_K);
                double rho_air = rho_air_finder(T_film_out_K);
                double Mu_air = Mu_air_finder(T_film_out_K);
                double nu_air = Nu_air_finder(Mu_air, rho_air);
                double pr_air = pr_air_finder(T_film_out_K);
                double beta_air = 1.0 / T_film_out_K;

                double Nu_out;

                if (wind_active == 1) {
                    double Re = Reynolds(Wind_Speed_second, d, nu_air);
                    Nu_out = NU_forced_vertical(Re, pr_air);
                    h_out_lower_new[m] = (Nu_out * k_air) / d;
                }
                else {
                    double Ra_out = raily_number(g, beta_air, temperature_diff_outside,
                                                 L_fuel_course, nu_air, pr_air);
                    Nu_out = NU_number_vertical(Ra_out, pr_air);
                    h_out_lower_new[m] = (Nu_out * k_air) / L_fuel_course;
                }
            }

            not_converged_body = 0;

            for (int m = 0; m < course_fuel; m++) {
                if (fabs(h_fuel_new[m] - h_fuel_old[m]) > Epsilon ||
                    fabs(h_out_lower_new[m] - h_out_lower_old[m]) > Epsilon) {
                    not_converged_body = 1;
                }
            }

            iter_body++;
        }

        // ===================== Body vapor convection iteration =====================

        if (body_vapor_exists) {

            int not_converged_vapor = 1;
            int iter_vapor = 1;

            while (not_converged_vapor ) {

                if (iter_vapor > 1) {
                    for (int m = 0; m < course_vapor; m++) {
                        h_inside_body_vapor_old[m] = h_inside_body_vapor_new[m];
                        h_out_upper_old[m] = h_out_upper_new[m];
                    }
                }

                for (int m = 0; m < course_vapor; m++) {

                    int j = course_number - (m + 1);

                    double L_course_vapor = course_height[j];

                    if (H_remain > SMALL && m == course_vapor - 1) {
                        L_course_vapor = H_remain_vapor;
                    }

                    double R_total = 1.0 / h_inside_body_vapor_old[m] +
                                     R_body[j] +
                                     1.0 / h_out_upper_old[m];

                    double q_solar = Q_solar_body_vapor[m] / A_effective_vapor_body[m];

                    double heat_flux_upper = (T_body_vapor - T_infinite -
                                              (q_solar / h_out_upper_old[m])) / R_total;

                    double inside_upper_body_temp = T_body_vapor -
                                                    (heat_flux_upper / h_inside_body_vapor_old[m]);

                    double inside_upper_temp_diff = fabs(T_body_vapor - inside_upper_body_temp);
                    double inside_upper_body_temp_K = Convert_to_Kelvin(inside_upper_body_temp);

                    beta_body_vapor[m] = 1.0 / inside_upper_body_temp_K;
                    Mu_body_vapor[m] = Mu_air_finder(inside_upper_body_temp_K);
                    rho_body_vapor[m] = rho_air_finder(inside_upper_body_temp_K);
                    Nu_body_vapor[m] = Nu_air_finder(Mu_body_vapor[m], rho_body_vapor[m]);
                    pr_body_vapor[m] = pr_air_finder(inside_upper_body_temp_K);
                    k_body_vapor[m] = k_air_finder(inside_upper_body_temp_K);

                    double Ra_vapor_body = raily_number(g, beta_body_vapor[m],
                                                        inside_upper_temp_diff,
                                                        L_course_vapor,
                                                        Nu_body_vapor[m],
                                                        pr_body_vapor[m]);

                    double Nu_vapor_body = NU_number_vertical(Ra_vapor_body, pr_body_vapor[m]);

                    h_inside_body_vapor_new[m] = (Nu_vapor_body * k_body_vapor[m]) / L_course_vapor;

                    double heat_flux_upper_out = heat_flux_upper + q_solar;
                    double outside_body_temp = T_infinite + (heat_flux_upper_out / h_out_upper_old[m]);

                    double temperature_diff_outside = fabs(outside_body_temp - T_infinite);
                    double T_film_out = (outside_body_temp + T_infinite) / 2.0;
                    double T_film_out_K = Convert_to_Kelvin(T_film_out);

                    double k_air = k_air_finder(T_film_out_K);
                    double rho_air = rho_air_finder(T_film_out_K);
                    double Mu_air = Mu_air_finder(T_film_out_K);
                    double nu_air = Nu_air_finder(Mu_air, rho_air);
                    double pr_air = pr_air_finder(T_film_out_K);
                    double beta_air = 1.0 / T_film_out_K;

                    double Nu_out;

                    if (wind_active == 1) {
                        double Re = Reynolds(Wind_Speed_second, d, nu_air);
                        Nu_out = NU_forced_vertical(Re, pr_air);
                        h_out_upper_new[m] = (Nu_out * k_air) / d;
                    }
                    else {
                        double Ra_out = raily_number(g, beta_air, temperature_diff_outside,
                                                     L_course_vapor, nu_air, pr_air);
                        Nu_out = NU_number_vertical(Ra_out, pr_air);
                        h_out_upper_new[m] = (Nu_out * k_air) / L_course_vapor;
                    }
                }

                not_converged_vapor = 0;

                for (int m = 0; m < course_vapor; m++) {
                    if (fabs(h_inside_body_vapor_new[m] - h_inside_body_vapor_old[m]) > Epsilon ||
                        fabs(h_out_upper_new[m] - h_out_upper_old[m]) > Epsilon) {
                        not_converged_vapor = 1;
                    }
                }

                iter_vapor++;
            }
        }

        // ===================== Roof convection iteration =====================

        int iter_roof = 1;

        while ((fabs(h_vapor_new - h_vapor_old) > Epsilon ||
               fabs(h_outroof_new - h_outroof_old) > Epsilon)) {

            if (iter_roof > 1) {
                h_vapor_old = h_vapor_new;
                h_outroof_old = h_outroof_new;
            }

            double R_total_roof_iter = (1.0 / h_vapor_old) + R_roof + (1.0 / h_outroof_old);

            double q_solar_roof = Q_solar_roof / A_roof;

            double heat_flux_roof = (T_roof_vapor - T_infinite -
                                     (q_solar_roof / h_outroof_old)) / R_total_roof_iter;

            double T_roof_inside = T_roof_vapor - (heat_flux_roof / h_vapor_old);
            double temperature_diff_inside_roof = fabs(T_roof_vapor - T_roof_inside);

            double T_roof_inside_K = Convert_to_Kelvin(T_roof_inside);

            double beta_vapor = 1.0 / T_roof_inside_K;
            double Mu_vapor = Mu_air_finder(T_roof_inside_K);
            double rho_vapor = rho_air_finder(T_roof_inside_K);
            double nu_vapor = Nu_air_finder(Mu_vapor, rho_vapor);
            double pr_vapor = pr_air_finder(T_roof_inside_K);
            double k_vapor = k_air_finder(T_roof_inside_K);

            double Ra_vapor = raily_number(g, beta_vapor,
                                           temperature_diff_inside_roof,
                                           H_roof, nu_vapor, pr_vapor);

            double Nu_vapor_roof = NU_number_vertical(Ra_vapor, pr_vapor);

            h_vapor_new = (Nu_vapor_roof * k_vapor) / H_roof;

            double heat_flux_roof_out = heat_flux_roof + q_solar_roof;
            double T_roof_out = T_infinite + (heat_flux_roof_out / h_outroof_old);

            double temperature_diff_outside_roof = fabs(T_roof_out - T_infinite);
            double T_film_roof_out = (T_roof_out + T_infinite) / 2.0;
            double T_film_roof_out_K = Convert_to_Kelvin(T_film_roof_out);

            double k_air_roof = k_air_finder(T_film_roof_out_K);
            double rho_air_roof = rho_air_finder(T_film_roof_out_K);
            double Mu_air_roof = Mu_air_finder(T_film_roof_out_K);
            double nu_air_roof = Nu_air_finder(Mu_air_roof, rho_air_roof);
            double pr_air_roof = pr_air_finder(T_film_roof_out_K);
            double beta_air_roof = 1.0 / T_film_roof_out_K;

            double Nu_out_roof;

            if (wind_active == 1) {
                double Re_roof = Reynolds(Wind_Speed_second, s, nu_air_roof);
                Nu_out_roof = NU_forced_horizontal(Re_roof, pr_air_roof);
                h_outroof_new = (Nu_out_roof * k_air_roof) / s;
            }
            else {
                double Ra_out_roof = raily_number(g, beta_air_roof,
                                                  temperature_diff_outside_roof,
                                                  H_roof, nu_air_roof, pr_air_roof);

                Nu_out_roof = NU_number_vertical(Ra_out_roof, pr_air_roof);

                h_outroof_new = (Nu_out_roof * k_air_roof) / H_roof;
            }

            iter_roof++;
        }

        // ===================== Base convection iteration =====================

        int iter_base = 1;

        while ((fabs(h_fuel_base_new - h_fuel_base_old) > Epsilon)) {

            if (iter_base > 1) {
                h_fuel_base_old = h_fuel_base_new;
            }

            double R_base_iter = 1.0 / h_fuel_base_old + R_base_steel + R_concrete;

            double heat_flux_base = (T_fuel - T_ground) / R_base_iter;

            double T_base_inside = T_fuel - (heat_flux_base / h_fuel_base_old);

            double temperature_diff_base = fabs(T_fuel - T_base_inside);

            double Ra_base = raily_number(g, beta_fuel, temperature_diff_base,
                                          Le, nu_fuel, pr_fuel);

            double Nu_base = NU_number_horizontal_n(Ra_base);

            h_fuel_base_new = (Nu_base * k_fuel) / Le;

            iter_base++;
        }

        // ===================== Heat transfer between vapor and fuel / vapor and vapor =====================

        double h_vf_body = 0.0;
        double h_vf_roof = 0.0;
        double h_roof_body = 0.0;

        double Q_vf_body = 0.0;          // positive: fuel -> body vapor
        double Q_vf_roof = 0.0;          // positive: fuel -> roof vapor
        double Q_roof_body_vapor = 0.0;  // positive: roof vapor -> body vapor

        if (body_vapor_exists) {
            // Fuel is in contact with body vapor when the cylindrical body is not full.
            double delta_T_vf = fabs(T_fuel - T_body_vapor);

            double T_film_vf = (T_fuel + T_body_vapor) / 2.0;
            double T_film_vf_K = Convert_to_Kelvin(T_film_vf);

            double beta_vf = 1.0 / T_film_vf_K;
            double mu_vf = Mu_air_finder(T_film_vf_K);
            double rho_vf = rho_air_finder(T_film_vf_K);
            double k_vf = k_air_finder(T_film_vf_K);
            double pr_vf = pr_air_finder(T_film_vf_K);
            double nu_vf = Nu_air_finder(mu_vf, rho_vf);

            double Ra_vf = raily_number(g, beta_vf, delta_T_vf, Le, nu_vf, pr_vf);
            double Nu_vf = NU_number_horizontal_n(Ra_vf);

            h_vf_body = (Nu_vf * k_vf) / Le;
            Q_vf_body = h_vf_body * A_base * (T_fuel - T_body_vapor);
        }

        if (!body_vapor_exists && roof_vapor_exists) {
            // Cylindrical body is full: roof vapor is directly above the fuel surface.
            double delta_T_rf = fabs(T_fuel - T_roof_vapor);

            double T_film_rf = (T_fuel + T_roof_vapor) / 2.0;
            double T_film_rf_K = Convert_to_Kelvin(T_film_rf);

            double beta_rf = 1.0 / T_film_rf_K;
            double mu_rf = Mu_air_finder(T_film_rf_K);
            double rho_rf = rho_air_finder(T_film_rf_K);
            double k_rf = k_air_finder(T_film_rf_K);
            double pr_rf = pr_air_finder(T_film_rf_K);
            double nu_rf = Nu_air_finder(mu_rf, rho_rf);

            double Ra_rf = raily_number(g, beta_rf, delta_T_rf, Le, nu_rf, pr_rf);
            double Nu_rf = NU_number_horizontal_n(Ra_rf);

            h_vf_roof = (Nu_rf * k_rf) / Le;
            Q_vf_roof = h_vf_roof * A_base * (T_fuel - T_roof_vapor);
        }

        if (body_vapor_exists && roof_vapor_exists) {
            // Heat transfer between roof vapor and body vapor.
            double delta_T_rb = fabs(T_roof_vapor - T_body_vapor);

            double T_film_rb = (T_roof_vapor + T_body_vapor) / 2.0;
            double T_film_rb_K = Convert_to_Kelvin(T_film_rb);

            double beta_rb = 1.0 / T_film_rb_K;
            double mu_rb = Mu_air_finder(T_film_rb_K);
            double rho_rb = rho_air_finder(T_film_rb_K);
            double k_rb = k_air_finder(T_film_rb_K);
            double pr_rb = pr_air_finder(T_film_rb_K);
            double nu_rb = Nu_air_finder(mu_rb, rho_rb);

            double Ra_rb = raily_number(g, beta_rb, delta_T_rb, H_roof, nu_rb, pr_rb);
            double Nu_rb = NU_number_horizontal_n(Ra_rb);

            h_roof_body = (Nu_rb * k_rb) / H_roof;
            Q_roof_body_vapor = h_roof_body * A_base * (T_roof_vapor - T_body_vapor);
        }

        // ===================== Update guesses =====================

        h_fuel = 0.0;
        h_out_lower = 0.0;

        for (int m = 0; m < course_fuel; m++) {
            h_fuel += h_fuel_new[m];
            h_out_lower += h_out_lower_new[m];
        }

        h_fuel /= course_fuel;
        h_out_lower /= course_fuel;

        h_vapor = h_vapor_new;
        h_roof_out = h_outroof_new;
        h_fuel_base = h_fuel_base_new;

        if (course_vapor > 0) {
            h_inside_body_vapor_guess = 0.0;
            h_out_upper_guess = 0.0;

            for (int m = 0; m < course_vapor; m++) {
                h_inside_body_vapor_guess += h_inside_body_vapor_new[m];
                h_out_upper_guess += h_out_upper_new[m];
            }

            h_inside_body_vapor_guess /= course_vapor;
            h_out_upper_guess /= course_vapor;
        }

        // ===================== Q body fuel =====================

        double Q_body_final = 0.0;

        for (int m = 0; m < course_fuel; m++) {

            double L_fuel_course = course_height[m];

            if (H_remain > SMALL && m == course_fuel - 1) {
                L_fuel_course = H_remain;
            }

            double R_total_body_lower = 1.0 / h_fuel_new[m] +
                                        R_body[m] +
                                        1.0 / h_out_lower_new[m];

            double U_body_lower = 1.0 / R_total_body_lower;

            double Q_body_course = U_body_lower * P_base * L_fuel_course *
                                   (T_fuel - T_infinite);

            Q_body_final += Q_body_course;
        }

        // ===================== Q body vapor =====================

        double Q_body_vapor_final = 0.0;

        if (body_vapor_exists) {
            for (int m = 0; m < course_vapor; m++) {

                int j = course_number - (m + 1);

                double L_vapor_course = course_height[j];

                if (H_remain > SMALL && m == course_vapor - 1) {
                    L_vapor_course = H_remain_vapor;
                }

                double R_total_body_upper = 1.0 / h_inside_body_vapor_new[m] +
                                            R_body[j] +
                                            1.0 / h_out_upper_new[m];

                double U_body_upper = 1.0 / R_total_body_upper;

                double Q_body_vapor_course = U_body_upper * P_base * L_vapor_course *
                                             (T_body_vapor - T_infinite);

                Q_body_vapor_final += Q_body_vapor_course;
            }
        }

        // ===================== Q roof =====================

        double R_total_roof = 1.0 / h_vapor_new + R_roof + 1.0 / h_outroof_new;
        double U_roof = 1.0 / R_total_roof;
        double Q_roof = U_roof * A_roof * (T_roof_vapor - T_infinite);

        // ===================== Q base =====================

        double R_total_base = 1.0 / h_fuel_base_new + R_base_steel + R_concrete;
        double U_base = 1.0 / R_total_base;
        double Q_base = U_base * A_base * (T_fuel_base - T_ground);

        // ===================== Q solar total =====================

        double Q_solar_body_fuel_final = 0.0;
        double Q_solar_body_vapor_final = 0.0;

        for (int m = 0; m < course_fuel; m++) {
            Q_solar_body_fuel_final += Q_solar_body_fuel[m];
        }

        for (int m = 0; m < course_vapor; m++) {
            Q_solar_body_vapor_final += Q_solar_body_vapor[m];
        }

        Q_solar = Q_solar_body_fuel_final +
                  Q_solar_body_vapor_final +
                  Q_solar_roof;

        // ===================== Q total fuel / body vapor / roof vapor =====================
        // Positive Q_total means heat leaves that control volume, so temperature decreases.

        Q_total_fuel = Q_base +
                       Q_body_final +
                       Q_vf_body +
                       Q_vf_roof -
                       Q_solar_body_fuel_final;

        if (body_vapor_exists) {
            Q_total_body_vapor = Q_body_vapor_final -
                                 Q_solar_body_vapor_final -
                                 Q_vf_body -
                                 Q_roof_body_vapor;
        }
        else {
            Q_total_body_vapor = 0.0;
        }

        if (roof_vapor_exists) {
            Q_total_roof_vapor = Q_roof -
                                 Q_solar_roof -
                                 Q_vf_roof +
                                 Q_roof_body_vapor;
        }
        else {
            Q_total_roof_vapor = 0.0;
        }

        // ===================== Energy counters =====================

        E_solar_total += Q_solar * dt;
        E_body_fuel_loss_total += Q_body_final * dt;
        E_body_vapor_loss_total += Q_body_vapor_final * dt;
        E_base_loss_total += Q_base * dt;
        E_roof_loss_total += Q_roof * dt;

        E_fuel_net_total += Q_total_fuel * dt;
        E_body_vapor_net_total += Q_total_body_vapor * dt;
        E_roof_vapor_net_total += Q_total_roof_vapor * dt;

        // ===================== Temperature update =====================

        fuel_mass = rho_fuel * V_fuel;

        T_fuel = T_fuel - ((Q_total_fuel * dt) / (fuel_mass * cp_fuel));
        T_fuel_final = T_fuel;

        if (body_vapor_exists) {
            double T_body_vapor_mass_K = Convert_to_Kelvin(T_body_vapor);
            double rho_body_vapor_avg = rho_air_finder(T_body_vapor_mass_K);
            double cp_body_vapor_avg = cp_air_finder(T_body_vapor_mass_K);

            double body_vapor_mass = rho_body_vapor_avg * V_body_vapor;

            T_body_vapor = T_body_vapor -
                           ((Q_total_body_vapor * dt) / (body_vapor_mass * cp_body_vapor_avg));
        }

        if (roof_vapor_exists) {
            double T_roof_vapor_mass_K = Convert_to_Kelvin(T_roof_vapor);
            double rho_roof_vapor = rho_air_finder(T_roof_vapor_mass_K);
            double cp_roof_vapor = cp_air_finder(T_roof_vapor_mass_K);

            double roof_vapor_mass = rho_roof_vapor * V_roof_vapor;

            T_roof_vapor = T_roof_vapor -
                           ((Q_total_roof_vapor * dt) / (roof_vapor_mass * cp_roof_vapor));
        }
    }

    fuel_mass = rho_fuel * V_fuel;
    fuel_energy_drop = fuel_mass * cp_fuel * (T_fuel_initial - T_fuel_final);

    // ===================== Output =====================

    printf("\n T final = %f", T_fuel_final);
    if (body_vapor_exists) {
        printf("\n T body vapor final = %f", T_body_vapor);
    }
    else {
        printf("\n No body vapor in full tank");
    }
    printf("\n T roof vapor final = %f", T_roof_vapor);

    printf("\n Q solar last step = %f", Q_solar);
    printf("\n Q fuel last step = %f", Q_total_fuel);
    printf("\n Q body vapor last step = %f", Q_total_body_vapor);
    printf("\n Q roof vapor last step = %f", Q_total_roof_vapor);

    double total_external_net_heat_loss =
        E_body_fuel_loss_total +
        E_body_vapor_loss_total +
        E_base_loss_total +
        E_roof_loss_total -
        E_solar_total;

    double total_control_volume_energy_drop =
        E_fuel_net_total +
        E_body_vapor_net_total +
        E_roof_vapor_net_total;

    double energy_balance_error =
        total_external_net_heat_loss - total_control_volume_energy_drop;

    double energy_balance_error_percent = 0.0;

    if (fabs(total_control_volume_energy_drop) > SMALL) {
        energy_balance_error_percent = fabs(energy_balance_error) /
                                       fabs(total_control_volume_energy_drop) * 100.0;
    }

    printf("\n E solar total = %f MJ", E_solar_total / 1000000.0);
    printf("\n E body fuel loss total = %f MJ", E_body_fuel_loss_total / 1000000.0);
    printf("\n E body vapor loss total = %f MJ", E_body_vapor_loss_total / 1000000.0);
    printf("\n E base loss total = %f MJ", E_base_loss_total / 1000000.0);
    printf("\n E roof loss total = %f MJ\n", E_roof_loss_total / 1000000.0);

    printf("\n Fuel mass = %f kg", fuel_mass);
    printf("\n Fuel energy drop from final temperature = %f MJ", fuel_energy_drop / 1000000.0);
    printf("\n Fuel net heat loss integral = %f MJ", E_fuel_net_total / 1000000.0);

    printf("\n Total external net heat loss = %f MJ",
           total_external_net_heat_loss / 1000000.0);
    printf("\n Total control-volume energy drop = %f MJ",
           total_control_volume_energy_drop / 1000000.0);
    printf("\n Energy balance error = %f MJ", energy_balance_error / 1000000.0);
    printf("\n Energy balance error percent = %f %%", energy_balance_error_percent);


    return 0;
}