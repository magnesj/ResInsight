###################################################################################
# This example creates a regular surface, and shows contour lines and a surface
# draped on the grid cells in a 3D view.
###################################################################################

import rips

resinsight = rips.Instance.find()
case = resinsight.project.cases()[0]

surface_collection = resinsight.project.descendants(rips.SurfaceCollection)[0]
folder = surface_collection.add_folder(folder_name="Display example")
surface = folder.new_regular_surface(name="Example surface", nx=10, ny=10)

view = case.create_view()

# Settings can be changed for all surfaces in the view ...
collection = view.descendants(rips.SurfaceInViewCollection)[0]
collection_settings = collection.display_settings()
collection_settings.show_contour_lines = True
collection_settings.update()

# ... or for a single surface, by not using the collection settings
surface_in_view = view.surface_in_view(surface=surface)
surface_in_view.use_collection_settings = False
surface_in_view.update()

settings = surface_in_view.display_settings()
settings.show_contour_lines = True
settings.project_surface_on_geometry = True
settings.project_lines_on_geometry = True
settings.line_thickness = 2
settings.update()
