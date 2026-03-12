all:
	g++ julia_set.cpp include/glad/glad.c imgui/*.cpp backends/imgui_impl_glfw.cpp backends/imgui_impl_opengl3.cpp -Iinclude -Iimgui -Ibackends -Llib -lglfw3 -lopengl32 -lgdi32 -o julia_sev