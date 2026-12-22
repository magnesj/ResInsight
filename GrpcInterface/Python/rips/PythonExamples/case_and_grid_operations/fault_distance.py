###################################################################################
# This example prints the distance to and the name of the fault closest to a point
###################################################################################

import rips
import sys

resinsight = rips.Instance.find()

cases = resinsight.project.cases()
if len(cases) == 0:
    sys.exit(1)

case = cases[0]
print("Using case: " + case.name)

# random test point (positive Z for depth)
point_x = 5039.84
point_y = 6303.76
point_z = 4144.21

print(f"Looking for closest fault to point {point_x:f}, {point_y:f}, {point_z:f}:")

faultname, distance, facename = case.distance_to_closest_fault(
    point_x, point_y, point_z
)

if facename == "":
    print("- No fault found!")
else:
    print(
        f"- Distance to closest fault {faultname} is {distance:f}, closest face direction is {facename}"
    )
