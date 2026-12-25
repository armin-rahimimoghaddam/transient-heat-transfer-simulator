import os
import sys
import subprocess
import threading
import tkinter as tk
from tkinter import messagebox, ttk


# ===================== Paths =====================

if getattr(sys, "frozen", False):
    PROJECT_DIR = os.path.dirname(sys.executable)
else:
    PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))

EXE_CANDIDATES = [
    os.path.join(PROJECT_DIR, "cmake-build-debug", "Heat_transfer.exe"),
    os.path.join(PROJECT_DIR, "cmake-build-release", "Heat_transfer.exe"),
    os.path.join(PROJECT_DIR, "Heat_transfer.exe"),
]


def find_exe():
    for path in EXE_CANDIDATES:
        if os.path.exists(path):
            return path
    return None


# ===================== Helper functions =====================

def set_entries_state(entries, enabled):
    state = "normal" if enabled else "disabled"
    for entry in entries:
        entry.config(state=state)


def toggle_sun():
    set_entries_state(
        [solar_entry, sun_hours_entry, sun_days_entry],
        sun_var.get()
    )


def toggle_wind():
    set_entries_state(
        [wind_speed_entry, windy_hours_entry],
        wind_var.get()
    )


def get_entry_value(entry, name):
    value = entry.get().strip()

    if value == "":
        raise ValueError(f"{name} is empty.")

    return value


def build_input_text():
    inputs = []

    # The input order matches the C program.

    inputs.append("1" if sun_var.get() else "0")

    inputs.append(get_entry_value(days_entry, "Days"))
    inputs.append(get_entry_value(t_amb1_entry, "Ambient first day"))
    inputs.append(get_entry_value(t_amb2_entry, "Ambient last day"))

    inputs.append(tank_var.get())

    inputs.append(get_entry_value(t_fuel_entry, "Fuel temperature"))
    inputs.append(get_entry_value(h_fuel_entry, "Fuel height"))
    inputs.append(get_entry_value(rho_entry, "Fuel density"))
    inputs.append(get_entry_value(mu_entry, "Fuel dynamic viscosity"))
    inputs.append(get_entry_value(cp_entry, "Fuel cp"))
    inputs.append(get_entry_value(k_entry, "Fuel thermal conductivity"))
    inputs.append(get_entry_value(beta_entry, "Fuel beta"))

    if sun_var.get():
        inputs.append(get_entry_value(solar_entry, "Solar irradiance"))
        inputs.append(get_entry_value(sun_hours_entry, "Sun hours per day"))
        inputs.append(get_entry_value(sun_days_entry, "Sunny days"))

    inputs.append("1" if wind_var.get() else "0")

    if wind_var.get():
        inputs.append(get_entry_value(wind_speed_entry, "Wind speed"))
        inputs.append(get_entry_value(windy_hours_entry, "Windy hours per day"))

    return "\n".join(inputs) + "\n"


def extract_value_after_equal(line):
    if "=" in line:
        return line.split("=", 1)[1].strip()
    return line.strip()


def clean_c_output(stdout_text):
    """
    Raw C output includes prompts and simulation conditions.
    Keep the output starting from the first relevant result.
    """

    if not stdout_text:
        return ""

    lower_text = stdout_text.lower()

    markers = [
        "t final",
        "final fuel temperature",
        "fuel final temperature",
        "fuel temperature final",
        "fuel mass",
        "total external net heat loss",
    ]

    start_positions = []

    for marker in markers:
        position = lower_text.find(marker)
        if position != -1:
            start_positions.append(position)

    if not start_positions:
        return stdout_text.strip()

    start_position = min(start_positions)
    return stdout_text[start_position:].strip()


def reset_summary_values():
    final_fuel_temp_var.set("-")
    body_vapor_temp_var.set("-")
    roof_vapor_temp_var.set("-")
    fuel_mass_var.set("-")
    external_heat_loss_var.set("-")
    energy_error_var.set("-")


def update_summary_values(cleaned_output):
    reset_summary_values()

    lines = cleaned_output.splitlines()

    for line in lines:
        clean_line = line.strip()
        lower_line = clean_line.lower()

        value = extract_value_after_equal(clean_line)

        if "body vapor" in lower_line and "t" in lower_line and "final" in lower_line:
            body_vapor_temp_var.set(value)

        elif "roof vapor" in lower_line and "t" in lower_line and "final" in lower_line:
            roof_vapor_temp_var.set(value)

        elif lower_line.startswith("t final") or "final fuel temperature" in lower_line:
            final_fuel_temp_var.set(value)

        elif "fuel mass" in lower_line:
            fuel_mass_var.set(value)

        elif "total external net heat loss" in lower_line:
            external_heat_loss_var.set(value)

        elif "error" in lower_line:
            energy_error_var.set(value)


# ===================== Run functions =====================

def start_simulation_ui():
    status_var.set("Running simulation... Please wait.")
    run_button.config(state="disabled", text="Running...")

    progress_bar.pack(fill="x", padx=10, pady=(3, 6))
    progress_bar.start(10)

    reset_summary_values()

    output_box.config(state="normal")
    output_box.delete("1.0", tk.END)
    output_box.insert(tk.END, "Simulation is running...\nPlease wait...\n")
    output_box.config(state="disabled")


def finish_simulation_ui():
    progress_bar.stop()
    progress_bar.pack_forget()
    run_button.config(state="normal", text="Run Simulation")


def show_result(stdout_text, stderr_text, return_code):
    finish_simulation_ui()

    cleaned_output = clean_c_output(stdout_text)
    update_summary_values(cleaned_output)

    output_box.config(state="normal")
    output_box.delete("1.0", tk.END)

    if cleaned_output:
        output_box.insert(tk.END, cleaned_output)
    else:
        output_box.insert(tk.END, "No output received from the simulation.")

    if stderr_text:
        output_box.insert(tk.END, "\n\nSTDERR:\n")
        output_box.insert(tk.END, stderr_text)

    output_box.insert(tk.END, f"\n\nProcess finished with exit code {return_code}")

    if return_code == 0:
        status_var.set("Finished successfully.")
    else:
        status_var.set("Finished with error.")

    output_box.config(state="disabled")


def show_error(error_message):
    finish_simulation_ui()
    messagebox.showerror("Error", error_message)
    status_var.set("Error.")


def run_c_program_in_thread(exe_path, input_text):
    try:
        startupinfo = None
        creationflags = 0

        # Prevent a console window from opening on Windows.
        if os.name == "nt":
            startupinfo = subprocess.STARTUPINFO()
            startupinfo.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            creationflags = subprocess.CREATE_NO_WINDOW

        result = subprocess.run(
            [exe_path],
            input=input_text,
            text=True,
            capture_output=True,
            cwd=PROJECT_DIR,
            encoding="utf-8",
            errors="replace",
            startupinfo=startupinfo,
            creationflags=creationflags
        )

        root.after(
            0,
            lambda: show_result(result.stdout, result.stderr, result.returncode)
        )

    except Exception as error:
        root.after(0, lambda message=str(error): show_error(message))


def run_simulation():
    exe_path = find_exe()

    if exe_path is None:
        messagebox.showerror(
            "Executable not found",
            "Heat_transfer.exe was not found.\n\n"
            "Build the C project in CLion first to create the executable."
        )
        return

    tank_file = f"tank{tank_var.get()}.txt"
    tank_path = os.path.join(PROJECT_DIR, tank_file)

    if not os.path.isfile(tank_path):
        messagebox.showerror(
            "Tank data unavailable",
            f"{tank_file} is not available.\n\n"
            "The 35000 m³ tank dataset is currently available. "
            "The other tank datasets are pending."
        )
        return

    try:
        input_text = build_input_text()

    except ValueError as error:
        messagebox.showerror("Input error", str(error))
        return

    start_simulation_ui()

    thread = threading.Thread(
        target=run_c_program_in_thread,
        args=(exe_path, input_text)
    )
    thread.daemon = True
    thread.start()


# ===================== GUI =====================

root = tk.Tk()
root.title("Heat Transfer GUI")
root.geometry("950x820")
root.minsize(900, 760)


title_label = tk.Label(
    root,
    text="Heat Transfer Simulator",
    font=("Arial", 18, "bold")
)
title_label.pack(pady=8)


# ===================== Top container =====================

top_container = tk.Frame(root)
top_container.pack(fill="x", padx=12, pady=4)

top_container.columnconfigure(0, weight=1)
top_container.columnconfigure(1, weight=1)


# ===================== Simulation frame =====================

simulation_frame = tk.LabelFrame(top_container, text="Simulation", padx=10, pady=8)
simulation_frame.grid(row=0, column=0, sticky="nsew", padx=(0, 6), pady=4)

tk.Label(simulation_frame, text="Days:").grid(row=0, column=0, sticky="w", pady=3)
days_entry = tk.Entry(simulation_frame, width=18)
days_entry.grid(row=0, column=1, padx=8, pady=3)
days_entry.insert(0, "60")

tk.Label(simulation_frame, text="Ambient first day (°C):").grid(row=1, column=0, sticky="w", pady=3)
t_amb1_entry = tk.Entry(simulation_frame, width=18)
t_amb1_entry.grid(row=1, column=1, padx=8, pady=3)
t_amb1_entry.insert(0, "20")

tk.Label(simulation_frame, text="Ambient last day (°C):").grid(row=2, column=0, sticky="w", pady=3)
t_amb2_entry = tk.Entry(simulation_frame, width=18)
t_amb2_entry.grid(row=2, column=1, padx=8, pady=3)
t_amb2_entry.insert(0, "-2")


# ===================== Tank frame =====================

tank_frame = tk.LabelFrame(top_container, text="Tank", padx=10, pady=8)
tank_frame.grid(row=0, column=1, sticky="nsew", padx=(6, 0), pady=4)

tank_var = tk.StringVar(value="1")

tk.Radiobutton(
    tank_frame,
    text="35000 m³ storage",
    variable=tank_var,
    value="1"
).grid(row=0, column=0, sticky="w", pady=3)

tk.Radiobutton(
    tank_frame,
    text="20000 m³ storage (data pending)",
    variable=tank_var,
    value="2"
).grid(row=1, column=0, sticky="w", pady=3)

tk.Radiobutton(
    tank_frame,
    text="15000 m³ storage (data pending)",
    variable=tank_var,
    value="3"
).grid(row=2, column=0, sticky="w", pady=3)


# ===================== Fuel frame =====================

fuel_frame = tk.LabelFrame(root, text="Fuel", padx=10, pady=8)
fuel_frame.pack(fill="x", padx=12, pady=4)

for col in range(4):
    fuel_frame.columnconfigure(col, weight=1)

tk.Label(fuel_frame, text="Initial fuel temp (°C):").grid(row=0, column=0, sticky="w", pady=3)
t_fuel_entry = tk.Entry(fuel_frame, width=16)
t_fuel_entry.grid(row=0, column=1, padx=8, pady=3, sticky="w")
t_fuel_entry.insert(0, "20")

tk.Label(fuel_frame, text="Fuel height (m):").grid(row=0, column=2, sticky="w", pady=3)
h_fuel_entry = tk.Entry(fuel_frame, width=16)
h_fuel_entry.grid(row=0, column=3, padx=8, pady=3, sticky="w")
h_fuel_entry.insert(0, "2")

tk.Label(fuel_frame, text="Density ρ (kg/m³):").grid(row=1, column=0, sticky="w", pady=3)
rho_entry = tk.Entry(fuel_frame, width=16)
rho_entry.grid(row=1, column=1, padx=8, pady=3, sticky="w")
rho_entry.insert(0, "843.8")

tk.Label(fuel_frame, text="Dynamic viscosity μ (Pa.s):").grid(row=1, column=2, sticky="w", pady=3)
mu_entry = tk.Entry(fuel_frame, width=16)
mu_entry.grid(row=1, column=3, padx=8, pady=3, sticky="w")
mu_entry.insert(0, "0.002")

tk.Label(fuel_frame, text="Specific heat cp (J/kg.K):").grid(row=2, column=0, sticky="w", pady=3)
cp_entry = tk.Entry(fuel_frame, width=16)
cp_entry.grid(row=2, column=1, padx=8, pady=3, sticky="w")
cp_entry.insert(0, "1847")

tk.Label(fuel_frame, text="Thermal conductivity k (W/m.K):").grid(row=2, column=2, sticky="w", pady=3)
k_entry = tk.Entry(fuel_frame, width=16)
k_entry.grid(row=2, column=3, padx=8, pady=3, sticky="w")
k_entry.insert(0, "0.1256")

tk.Label(fuel_frame, text="Beta β (1/K):").grid(row=3, column=0, sticky="w", pady=3)
beta_entry = tk.Entry(fuel_frame, width=16)
beta_entry.grid(row=3, column=1, padx=8, pady=3, sticky="w")
beta_entry.insert(0, "0.00085")


# ===================== Sun and Wind side by side =====================

weather_container = tk.Frame(root)
weather_container.pack(fill="x", padx=12, pady=4)

weather_container.columnconfigure(0, weight=1)
weather_container.columnconfigure(1, weight=1)


# ===================== Sun frame =====================

sun_frame = tk.LabelFrame(weather_container, text="Sun", padx=10, pady=8)
sun_frame.grid(row=0, column=0, sticky="nsew", padx=(0, 6), pady=4)

sun_var = tk.BooleanVar(value=True)

sun_checkbox = tk.Checkbutton(
    sun_frame,
    text="Include Sun",
    variable=sun_var,
    command=toggle_sun
)
sun_checkbox.grid(row=0, column=0, columnspan=2, sticky="w", pady=3)

tk.Label(sun_frame, text="Solar irradiance G (W/m²):").grid(row=1, column=0, sticky="w", pady=3)
solar_entry = tk.Entry(sun_frame, width=18)
solar_entry.grid(row=1, column=1, padx=8, pady=3)
solar_entry.insert(0, "200")

tk.Label(sun_frame, text="Sun hours per day:").grid(row=2, column=0, sticky="w", pady=3)
sun_hours_entry = tk.Entry(sun_frame, width=18)
sun_hours_entry.grid(row=2, column=1, padx=8, pady=3)
sun_hours_entry.insert(0, "6")

tk.Label(sun_frame, text="Sunny days:").grid(row=3, column=0, sticky="w", pady=3)
sun_days_entry = tk.Entry(sun_frame, width=18)
sun_days_entry.grid(row=3, column=1, padx=8, pady=3)
sun_days_entry.insert(0, "60")


# ===================== Wind frame =====================

wind_frame = tk.LabelFrame(weather_container, text="Wind", padx=10, pady=8)
wind_frame.grid(row=0, column=1, sticky="nsew", padx=(6, 0), pady=4)

wind_var = tk.BooleanVar(value=True)

wind_checkbox = tk.Checkbutton(
    wind_frame,
    text="Include Wind",
    variable=wind_var,
    command=toggle_wind
)
wind_checkbox.grid(row=0, column=0, columnspan=2, sticky="w", pady=3)

tk.Label(wind_frame, text="Wind speed (km/hr):").grid(row=1, column=0, sticky="w", pady=3)
wind_speed_entry = tk.Entry(wind_frame, width=18)
wind_speed_entry.grid(row=1, column=1, padx=8, pady=3)
wind_speed_entry.insert(0, "10")

tk.Label(wind_frame, text="Windy hours per day:").grid(row=2, column=0, sticky="w", pady=3)
windy_hours_entry = tk.Entry(wind_frame, width=18)
windy_hours_entry.grid(row=2, column=1, padx=8, pady=3)
windy_hours_entry.insert(0, "10")


# ===================== Run button =====================

run_button = tk.Button(
    root,
    text="Run Simulation",
    font=("Arial", 13, "bold"),
    height=2,
    command=run_simulation
)
run_button.pack(fill="x", padx=12, pady=(8, 4))


# ===================== Status and progress bar =====================

status_var = tk.StringVar(value="Ready.")

status_label = tk.Label(
    root,
    textvariable=status_var,
    font=("Arial", 10)
)
status_label.pack(pady=(0, 3))

progress_bar = ttk.Progressbar(
    root,
    mode="indeterminate"
)

progress_bar.pack(fill="x", padx=12, pady=(0, 6))
progress_bar.pack_forget()


# ===================== Result summary frame =====================

summary_frame = tk.LabelFrame(root, text="Result Summary", padx=10, pady=8)
summary_frame.pack(fill="x", padx=12, pady=4)

for col in range(4):
    summary_frame.columnconfigure(col, weight=1)

final_fuel_temp_var = tk.StringVar(value="-")
body_vapor_temp_var = tk.StringVar(value="-")
roof_vapor_temp_var = tk.StringVar(value="-")
fuel_mass_var = tk.StringVar(value="-")
external_heat_loss_var = tk.StringVar(value="-")
energy_error_var = tk.StringVar(value="-")

tk.Label(summary_frame, text="Final fuel temp (°C):", font=("Arial", 9, "bold")).grid(row=0, column=0, sticky="w", pady=3)
tk.Label(summary_frame, textvariable=final_fuel_temp_var).grid(row=0, column=1, sticky="w", pady=3)

tk.Label(summary_frame, text="Body vapor temp (°C):", font=("Arial", 9, "bold")).grid(row=0, column=2, sticky="w", pady=3)
tk.Label(summary_frame, textvariable=body_vapor_temp_var).grid(row=0, column=3, sticky="w", pady=3)

tk.Label(summary_frame, text="Roof vapor temp (°C):", font=("Arial", 9, "bold")).grid(row=1, column=0, sticky="w", pady=3)
tk.Label(summary_frame, textvariable=roof_vapor_temp_var).grid(row=1, column=1, sticky="w", pady=3)

tk.Label(summary_frame, text="Fuel mass (kg):", font=("Arial", 9, "bold")).grid(row=1, column=2, sticky="w", pady=3)
tk.Label(summary_frame, textvariable=fuel_mass_var).grid(row=1, column=3, sticky="w", pady=3)

tk.Label(summary_frame, text="External net heat loss:", font=("Arial", 9, "bold")).grid(row=2, column=0, sticky="w", pady=3)
tk.Label(summary_frame, textvariable=external_heat_loss_var).grid(row=2, column=1, sticky="w", pady=3)

tk.Label(summary_frame, text="Energy balance error:", font=("Arial", 9, "bold")).grid(row=2, column=2, sticky="w", pady=3)
tk.Label(summary_frame, textvariable=energy_error_var).grid(row=2, column=3, sticky="w", pady=3)


# ===================== Output frame =====================

output_frame = tk.LabelFrame(root, text="Clean Output", padx=10, pady=8)
output_frame.pack(fill="both", expand=True, padx=12, pady=(4, 10))

output_box = tk.Text(output_frame, height=10, width=100)
output_box.pack(side="left", fill="both", expand=True)

scrollbar = tk.Scrollbar(output_frame, command=output_box.yview)
scrollbar.pack(side="right", fill="y")

output_box.config(yscrollcommand=scrollbar.set)


toggle_sun()
toggle_wind()

root.mainloop()
