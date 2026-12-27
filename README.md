# Transient Heat Transfer Simulator

I started this project during my mechanical engineering internship at MAPNA. The goal was to estimate how the temperature of diesel fuel inside large industrial storage tanks changes over time under different environmental conditions.

I developed the mathematical model and implemented the numerical calculations in C. A Python-based graphical interface was also added to make the program easier to use.

## Mathematical Model

The simulator uses a transient lumped-parameter model with three thermal control volumes:

- Liquid fuel
- Gas space above the fuel
- Gas space inside the conical roof

The model accounts for:

- Heat conduction through the steel walls, roof and tank foundation
- Natural and forced convection
- Solar radiation
- Changes in ambient temperature
- Wind speed and duration
- Different fuel levels and thermophysical properties

The tank wall is divided into sections with different steel thicknesses.

## Numerical Method

I used the explicit Euler method with a time step of one second to calculate temperature changes.

The convective heat transfer coefficients are calculated iteratively using correlations based on the Rayleigh, Reynolds, Prandtl and Nusselt numbers.

## Software Structure

- `simulation.c` — Mathematical model and numerical solver
- `gui.py` — Graphical user interface built with Python and Tkinter
- `tank1.txt` — Geometric and thermal properties of the available tank

The Python interface passes the user inputs to the C executable and displays the simulation results.

## Tank Configurations

| Tank capacity | Data availability |
| --- | --- |
| 35,000 m³ | Available |
| 20,000 m³ | Pending |
| 15,000 m³ | Pending |

The program is designed to support all three tank configurations. However, complete input data is currently available only for the 35,000 m³ tank.

## Simulation Outputs

- Final fuel temperature
- Final gas temperatures
- Fuel mass
- Total external net heat loss
- Energy balance error

## Software Interface and Sample Results

The screenshot below shows a 60-day simulation for the 35,000 m³ storage tank, including solar radiation and wind effects.

In this example, the fuel temperature decreased from 20°C to approximately 12.73°C as the ambient temperature gradually dropped from 20°C to -2°C.

![Heat transfer simulator interface and results](images/simulation-results.png)

## Model Limitations

The model assumes a uniform temperature within each control volume. It does not resolve local temperature distributions, fluid flow or thermal stratification.

It is a simplified thermal simulation rather than a CFD model. Further comparison with experimental or operational data is needed to assess its predictive accuracy.

## Technologies

- C
- Python
- Tkinter
- Numerical methods
- Heat transfer and thermodynamics
