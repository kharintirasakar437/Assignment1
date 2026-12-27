#ifdef WIN32
#include <Windows.h>
#endif
#include <GL/glew.h>
#define GLFW_DLL
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Shaders.h"
#include <stdio.h>
#include <iostream>
#include <vector>
#include <stack>
#include "tiny_obj_loader.h"

struct Mesh {
	GLuint objVAO;  
	int triangles;  
	float cx, cy, cz;
};


struct Master {
	GLuint vao;
	int indices;
};

GLuint program; 
Mesh fridge;
Mesh sofa;
Mesh chicken;
Mesh mug;
double theta, phi; 
double r;          
Master* tableLeg1;
Master* tableLeg2;
Master* tableLeg3;
Master* tableLeg4;
Master* tableFace;
Master* squarePlane;

glm::mat4 projection;   

float eyex = -5.0f, eyey = -25.0f, eyez = 15.0f; 
float angle = 1.57f;                            
float cx = eyex + cos(angle);                   
float cy = eyey + sin(angle);                   
float cz = eyez;                                
Master* createSquarePlane(float size) {
	Master* result = new Master;
	GLuint vao;
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	result->vao = vao;
	result->indices = 6;

	GLfloat vertices[] = {
		-size, -size, 0.0f,
		 size, -size, 0.0f,
		 size,  size, 0.0f,
		-size,  size, 0.0f
	};

	GLushort indices[] = {
		0, 1, 2,
		2, 3, 0
	};

	GLuint vbuffer, ibuffer;
	glGenBuffers(1, &vbuffer);
	glBindBuffer(GL_ARRAY_BUFFER, vbuffer);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glGenBuffers(1, &ibuffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	GLint vPosition = glGetAttribLocation(program, "vPosition");
	glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(vPosition);

	return result;
}

Mesh loadMesh(const std::string& filepath) {
	GLuint vbuffer;
	GLuint ibuffer;
	GLint vPosition;
	GLint vNormal;

	std::vector<tinyobj::shape_t> shapes;
	std::vector<tinyobj::material_t> materials;
	int nv, nn, ni, i;
	float xmin, ymin, zmin;
	float xmax, ymax, zmax;
	GLuint objVAO;
	glGenVertexArrays(1, &objVAO);
	glBindVertexArray(objVAO);
	std::string err = tinyobj::LoadObj(shapes, materials, filepath.c_str(), 0);
	if (!err.empty()) {
		std::cerr << err << std::endl;
		return { 0,0,0,0,0 };
	}

	if (shapes.empty()) {
		std::cerr << "No shapes found in " << filepath << std::endl;
		return { 0, 0,0,0,0 };
	}

	/* Retrieve the vertex coordinate data */
	nv = shapes[0].mesh.positions.size();
	GLfloat* vertices = new GLfloat[nv];
	for (i = 0; i < nv; i++) {
		vertices[i] = shapes[0].mesh.positions[i];
	}

	/* Find range of original coordinates */
	xmin = ymin = zmin = 1000000.0f;
	xmax = ymax = zmax = -1000000.0f;
	for (i = 0; i < nv / 3; i++) {
		if (vertices[3 * i] < xmin)     xmin = vertices[3 * i];
		if (vertices[3 * i] > xmax)     xmax = vertices[3 * i];
		if (vertices[3 * i + 1] < ymin) ymin = vertices[3 * i + 1];
		if (vertices[3 * i + 1] > ymax) ymax = vertices[3 * i + 1];
		if (vertices[3 * i + 2] < zmin) zmin = vertices[3 * i + 2];
		if (vertices[3 * i + 2] > zmax) zmax = vertices[3 * i + 2];
	}

	/* Calculate original center */
	float mesh_cx = (xmin + xmax) / 2.0f;
	float mesh_cy = (ymin + ymax) / 2.0f;
	float mesh_cz = (zmin + zmax) / 2.0f;
	printf("Successfully loaded %s -> Center: %f %f %f\n", filepath.c_str(), mesh_cx, mesh_cy, mesh_cz);

	/* Retrieve vertex normals */
	nn = shapes[0].mesh.normals.size();
	GLfloat* normals = new GLfloat[nn];
	for (i = 0; i < nn; i++) {
		normals[i] = shapes[0].mesh.normals[i];
	}

	/* Retrieve triangle indices */
	ni = shapes[0].mesh.indices.size();
	int triangles = ni / 3;
	GLushort* indices = new GLushort[ni];
	for (i = 0; i < ni; i++) {
		indices[i] = shapes[0].mesh.indices[i];
	}

	/* Load vertex coordinate and normal data into VBO */
	glGenBuffers(1, &vbuffer);
	glBindBuffer(GL_ARRAY_BUFFER, vbuffer);
	glBufferData(GL_ARRAY_BUFFER, (nv + nn) * sizeof(GLfloat), NULL, GL_STATIC_DRAW);
	glBufferSubData(GL_ARRAY_BUFFER, 0, nv * sizeof(GLfloat), vertices);
	glBufferSubData(GL_ARRAY_BUFFER, nv * sizeof(GLfloat), nn * sizeof(GLfloat), normals);

	/* Load vertex indices into IBO */
	glGenBuffers(1, &ibuffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * sizeof(GLushort), indices, GL_STATIC_DRAW);

	vPosition = glGetAttribLocation(program, "vPosition");
	glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(vPosition);

	vNormal = glGetAttribLocation(program, "vNormal");
	glVertexAttribPointer(vNormal, 3, GL_FLOAT, GL_FALSE, 0, (void*)(nv * sizeof(GLfloat)));
	glEnableVertexAttribArray(vNormal);
	delete[] vertices;
	delete[] normals;
	delete[] indices;
	return { objVAO, triangles, mesh_cx, mesh_cy, mesh_cz };
}

Master* cylinder(double radius, double height, int sides) {
	double* x;		// the x coordinates of the vertices
	double* y;		// the y coordinates of the vertices
	Master* result;
	GLuint vao;
	double angle;
	double dangle;
	int i;
	GLfloat* vertices;	// vertices to be stored in the buffer
	GLushort* indices;	// triangle indices to be stored in the buffer
	int j;
	int base;
	GLuint vbuffer;
	GLuint ibuffer;
	GLint vPosition;

	result = new Master;

	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	result->vao = vao;
	result->indices = 3 * 4 * sides;

	x = new double[sides];
	y = new double[sides];
	dangle = 6.28 / sides;
	angle = 0.0;
	for (i = 0; i < sides; i++) {
		x[i] = radius * cos(angle);
		y[i] = radius * sin(angle);
		angle += dangle;
	}

	vertices = new GLfloat[3 * 2 * (sides + 1)];
	j = 0;

	vertices[j++] = 0.0;
	vertices[j++] = 0.0;
	vertices[j++] = 0.0;
	for (i = 0; i < sides; i++) {
		vertices[j++] = x[i];
		vertices[j++] = y[i];
		vertices[j++] = 0.0;
	}

	vertices[j++] = 0.0;
	vertices[j++] = 0.0;
	vertices[j++] = height;
	for (i = 0; i < sides; i++) {
		vertices[j++] = x[i];
		vertices[j++] = y[i];
		vertices[j++] = height;
	}

	indices = new GLushort[3 * 4 * sides];
	j = 0;

	for (i = 0; i < sides; i++) {
		indices[j++] = 0;
		indices[j++] = i + 1;
		indices[j++] = i + 2;
	}
	indices[j - 1] = 1;

	base = sides + 1;
	for (i = 0; i < sides; i++) {
		indices[j++] = base;
		indices[j++] = base + i + 1;
		indices[j++] = base + i + 2;
	}
	indices[j - 1] = base + 1;

	for (i = 1; i < sides; i++) {
		indices[j++] = i;
		indices[j++] = base + i;
		indices[j++] = i + 1;
		indices[j++] = base + i;
		indices[j++] = base + i + 1;
		indices[j++] = i + 1;
	}
	indices[j++] = sides;
	indices[j++] = base + sides;
	indices[j++] = 1;
	indices[j++] = base + sides;
	indices[j++] = base + 1;
	indices[j++] = 1;

	glGenBuffers(1, &vbuffer);
	glBindBuffer(GL_ARRAY_BUFFER, vbuffer);
	glBufferData(GL_ARRAY_BUFFER, 3 * 2 * (sides + 1) * sizeof(GLfloat), vertices, GL_STATIC_DRAW);

	glGenBuffers(1, &ibuffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibuffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, 3 * 4 * sides * sizeof(GLushort), indices, GL_STATIC_DRAW);

	vPosition = glGetAttribLocation(program, "vPosition");
	glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, 0, 0);
	glEnableVertexAttribArray(vPosition);

	return(result);
}


void init() {
	int vs;
	int fs;


	
	/* Compile and build shader program */
	vs = buildShader(GL_VERTEX_SHADER, "assignment1.vs");
	fs = buildShader(GL_FRAGMENT_SHADER, "assignment1.fs");
	program = buildProgram(vs, fs, 0);

	/* Link attributes */
	glUseProgram(program);

	// TODO add objects
	fridge = loadMesh("heladera.obj");
	sofa = loadMesh("sofa.obj");
	chicken = loadMesh("chicken_01.obj");
	mug = loadMesh("Mug.obj");
	int widthLeg = 0.2f * 5;
	int heightLeg = 2.0f * 4;
	int widthFace = 2.0f * 5;
	int heightFace = 0.4f * 5;
	tableLeg1 = cylinder(widthLeg, heightLeg, 10);
	tableLeg2 = cylinder(widthLeg, heightLeg, 10);
	tableLeg3 = cylinder(widthLeg, heightLeg, 10);
	tableLeg4 = cylinder(widthLeg, heightLeg, 10);
	tableFace = cylinder(widthFace, heightFace, 6);
	// floor
	squarePlane = createSquarePlane(40.0f);


}

void framebufferSizeCallback(GLFWwindow* window, int w, int h) {
	if (h == 0) h = 1;
	float ratio = 1.0f * w / h;

	glfwMakeContextCurrent(window);
	glViewport(0, 0, w, h);
	projection = glm::perspective(0.7f, ratio, 1.0f, 2000.0f);

}

void display() {
	glm::mat4 view;
	glm::mat4 modelViewPerspective;
	int modelLoc;
	int colourLoc = glGetUniformLocation(program, "colour");
	int normalLoc;

	view = glm::lookAt(glm::vec3(eyex, eyey, eyez),
		glm::vec3(cx, cy, cz),
		glm::vec3(0.0f, 0.0f, 1.0f));
	glm::mat3 normal = glm::transpose(glm::inverse(glm::mat3(view)));
	std::stack<glm::mat4> matrixStack;
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(program);
	modelLoc = glGetUniformLocation(program, "model");
	normalLoc = glGetUniformLocation(program, "normalMat");
	glUniformMatrix3fv(normalLoc, 1, 0, glm::value_ptr(normal));
	// Floor
	glBindVertexArray(squarePlane->vao);
	glUniform4f(colourLoc, 95.0f / 255.0f, 35.0f / 255.0f, 35.0f / 255.0f, 1.0f);
	glm::mat4 modelPlane = glm::mat4(1.0f);
	modelPlane = glm::translate(modelPlane, glm::vec3(0.0f, 0.0f, 0.0f));
	modelPlane = glm::scale(modelPlane, glm::vec3(1.5f));
	modelViewPerspective = projection * view * modelPlane;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glDrawElements(GL_TRIANGLES, squarePlane->indices, GL_UNSIGNED_SHORT, NULL);

	// Fridge
	glBindVertexArray(fridge.objVAO);
	glUniform4f(colourLoc, 236.0f / 255.0f, 255.0f / 255.0f, 255.0f / 255.0f, 1.0f);
	glm::mat4 model2 = glm::mat4(1.0f);
	model2 = glm::translate(model2, glm::vec3(-35.0f, 12.0f,12.5f));

	model2 = glm::rotate(model2, 3.14159f, glm::vec3(0.0f, 0.0f, 1.0f));
	model2 = glm::rotate(model2, 4.71f, glm::vec3(1.0f, 0.0f, 0.0f));
	model2 = glm::rotate(model2, 3.14159f, glm::vec3(0.0f, 0.0f, 1.0f));
	model2 = glm::scale(model2, glm::vec3(0.8f));
	model2 = glm::translate(model2, glm::vec3(-fridge.cx, -fridge.cy, -fridge.cz));
	modelViewPerspective = projection * view * model2;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glDrawElements(GL_TRIANGLES, 3 * fridge.triangles, GL_UNSIGNED_SHORT, NULL);

	// Sofas
	glBindVertexArray(sofa.objVAO);
	glUniform4f(colourLoc, 155.0f / 255.0f, 36.0f / 255.0f, 36.0f / 255.0f, 1.0f);
	glm::mat4 model3 = glm::mat4(1.0f);
	model3 = glm::translate(model3, glm::vec3(0.0f, 45.0f, 4.5f - 0.84f));
	model3 = glm::rotate(model3, 1.57f, glm::vec3(1.0f, 0.0f, 0.0f));
	model3 = glm::scale(model3, glm::vec3(5.0f));
	model3 = glm::translate(model3, glm::vec3(-sofa.cx, -sofa.cy, -sofa.cz));
	modelViewPerspective = projection * view * model3;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glDrawElements(GL_TRIANGLES, 3 * sofa.triangles, GL_UNSIGNED_SHORT, NULL);

	glBindVertexArray(sofa.objVAO);
	glUniform4f(colourLoc, 155.0f / 255.0f, 36.0f / 255.0f, 36.0f / 255.0f, 1.0f);
	glm::mat4 model8 = glm::mat4(1.0f);
	model8 = glm::translate(model8, glm::vec3(0.0f, -47.5f, 4.5f-0.84f));
	model8 = glm::rotate(model8, (- 1.57f*4) / 2, glm::vec3(0.0f, 0.0f, 1.0f));
	model8 = glm::rotate(model8, 1.57f, glm::vec3(1.0f, 0.0f, 0.0f));
	model8 = glm::scale(model8, glm::vec3(5.0f));
	model8 = glm::translate(model8, glm::vec3(-sofa.cx, -sofa.cy, -sofa.cz));
	modelViewPerspective = projection * view * model8;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glDrawElements(GL_TRIANGLES, 3 * sofa.triangles, GL_UNSIGNED_SHORT, NULL);

	// A brown and white chicken
	glBindVertexArray(chicken.objVAO);
	glUniform4f(colourLoc, 245.0f / 255.0f, 255.0f / 255.0f, 255.0f / 255.0f, 1.0f);
	glm::mat4 model4 = glm::mat4(1.0f);
	model4 = glm::translate(model4, glm::vec3(40.0f, 8.5f, 5.0f));
	model4 = glm::rotate(model4, 4.71f, glm::vec3(1.0f, 0.0f, 0.0f));
	model4 = glm::rotate(model4, 3.14159f, glm::vec3(0.0f, 0.0f, 1.0f));
	model4 = glm::scale(model4, glm::vec3(0.05f));
	model4 = glm::translate(model4, glm::vec3(-chicken.cx, -chicken.cy, -chicken.cz));
	modelViewPerspective = projection * view * model4;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glDrawElements(GL_TRIANGLES, 3 * chicken.triangles, GL_UNSIGNED_SHORT, NULL);
	
	glBindVertexArray(chicken.objVAO);
	glUniform4f(colourLoc, 115.0f / 255.0f, 68.0f / 255.0f, 41.0f / 255.0f, 1.0f);
	glm::mat4 model7 = glm::mat4(1.0f);
	model7 = glm::translate(model7, glm::vec3(50.0f, 8.5f, (5.0-2.0)));
	model7 = glm::rotate(model7, 3.14159f, glm::vec3(0.0f, 0.0f, 1.0f));
	model7 = glm::rotate(model7, 4.71f, glm::vec3(1.0f, 0.0f, 0.0f));
	model7 = glm::rotate(model7, 3.14159f, glm::vec3(0.0f, 0.0f, 1.0f));
	model7 = glm::scale(model7, glm::vec3(0.03f));
	model7 = glm::translate(model7, glm::vec3(-chicken.cx, -chicken.cy, -chicken.cz));
	modelViewPerspective = projection * view * model7;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	
	glDrawElements(GL_TRIANGLES, 3 * chicken.triangles, GL_UNSIGNED_SHORT, NULL);

	glUniform4f(colourLoc, 230.0f / 255.0f, 201.0f / 255.0f, 82.0f / 255.0f, 1.0f);
	// Table root will group the table components so that they can more easily be drawn
	glm::mat4 tableRoot = glm::mat4(1.0f);
	tableRoot = glm::translate(tableRoot, glm::vec3(-5.0f, 4.0f, 0.0f));
	tableRoot = glm::rotate(tableRoot, 0.0f, glm::vec3(1.0f, 0.0f, 0.0f));
	matrixStack.push(tableRoot);

	
	glm::mat4 modelLeg1 = glm::translate(matrixStack.top(), glm::vec3(-3.0f, -3.0f, 0.0f));
	modelViewPerspective = projection * view * modelLeg1;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glBindVertexArray(tableLeg1->vao);
	glDrawElements(GL_TRIANGLES, tableLeg1->indices, GL_UNSIGNED_SHORT, NULL);
	

	
	glm::mat4 modelLeg2 = glm::translate(matrixStack.top(), glm::vec3(-3.0f, 3.0f, 0.0f));
	modelViewPerspective = projection * view * modelLeg2;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glBindVertexArray(tableLeg2->vao);
	glDrawElements(GL_TRIANGLES, tableLeg2->indices, GL_UNSIGNED_SHORT, NULL);
	

	
	glm::mat4 modelLeg3 = glm::translate(matrixStack.top(), glm::vec3(3.0f, -3.0f, 0.0f));
	modelViewPerspective = projection * view * modelLeg3;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glBindVertexArray(tableLeg3->vao);
	glDrawElements(GL_TRIANGLES, tableLeg3->indices, GL_UNSIGNED_SHORT, NULL);
	

	
	glm::mat4 modelLeg4 = glm::translate(matrixStack.top(), glm::vec3(3.0f, 3.0f, 0.0f));
	modelViewPerspective = projection * view * modelLeg4;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glBindVertexArray(tableLeg4->vao);
	glDrawElements(GL_TRIANGLES, tableLeg4->indices, GL_UNSIGNED_SHORT, NULL);
	
	glm::mat4 modelFace = glm::translate(matrixStack.top(), glm::vec3(0.0f, 0.0f, 8.0f));
	modelViewPerspective = projection * view * modelFace;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glBindVertexArray(tableFace->vao);
	glDrawElements(GL_TRIANGLES, tableFace->indices, GL_UNSIGNED_SHORT, NULL);

	// Mug drew ontop of table to give a more house like feeling
	glBindVertexArray(mug.objVAO);
	glUniform4f(colourLoc, 236.0f / 255.0f, 255.0f / 255.0f, 255.0f / 255.0f, 1.0f);
	glm::mat4 modelMug = glm::translate(modelFace, glm::vec3(0.0f, 0.0f, 2.5f));
	modelMug = glm::rotate(modelMug, 1.57f, glm::vec3(1.0f, 0.0f, 0.0f));
	modelMug = glm::scale(modelMug, glm::vec3(1.0f));
	modelMug = glm::translate(modelMug, glm::vec3(-mug.cx, -mug.cy, -mug.cz));
	modelViewPerspective = projection * view * modelMug;
	glUniformMatrix4fv(modelLoc, 1, 0, glm::value_ptr(modelViewPerspective));
	glDrawElements(GL_TRIANGLES, 3 * mug.triangles, GL_UNSIGNED_SHORT, NULL);	

	matrixStack.pop();
}                

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
	if (action == GLFW_PRESS || action == GLFW_REPEAT) {
		float moveSpeed = 3.0f;
		float turnSpeed = 0.1f;

		if (key == GLFW_KEY_W || key == GLFW_KEY_UP) {
			eyex += cos(angle) * moveSpeed;
			eyey += sin(angle) * moveSpeed;
		}
		if (key == GLFW_KEY_S || key == GLFW_KEY_DOWN) {
			eyex -= cos(angle) * moveSpeed;
			eyey -= sin(angle) * moveSpeed;
		}
		if (key == GLFW_KEY_A || key == GLFW_KEY_LEFT) {
			angle += turnSpeed;
		}
		if (key == GLFW_KEY_D || key == GLFW_KEY_RIGHT) {
			angle -= turnSpeed;
		}
		}

		cx = eyex + cos(angle);
		cy = eyey + sin(angle);
		cz = eyez;

		if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
			glfwSetWindowShouldClose(window, GLFW_TRUE);
		}
	}

void error_callback(int error, const char* description)
{
	fprintf(stderr, "Error: %s\n", description);
}


int main(int argc, char** argv) {
	GLFWwindow* window;

	glfwSetErrorCallback(error_callback);

	if (!glfwInit()) {
		fprintf(stderr, "can't initialize GLFW\n");
	}

	window = glfwCreateWindow(512, 512, "Assignment 1", NULL, NULL);

	if (!window) {
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
	glfwSetKeyCallback(window, key_callback);

	glfwMakeContextCurrent(window);
	GLenum error = glewInit();
	if (error != GLEW_OK) {
		printf("Error starting GLEW: %s\n", glewGetErrorString(error));
		exit(0);
	}

	glEnable(GL_DEPTH_TEST);
	glClearColor(1.0, 1.0, 1.0, 1.0);
	glViewport(0, 0, 512, 512);

	projection = glm::perspective(0.7f, 1.0f, 1.0f, 2000.0f);

	init();

	glfwSwapInterval(1);

	while (!glfwWindowShouldClose(window)) {
		display();
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwTerminate();
}