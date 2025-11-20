#pragma once
#include "game_object.h"

const glm::vec2 POWERUP_BASE_SIZE(60, 20);
const glm::vec2 POWERUP_BASE_VELOCITY(0.0f, 150.0f);

class PowerUp : public GameObject
{
public:
	// Global scale applied to all powerups (set by Game based on framebuffer size)
	static GLfloat Scale;

	// PowerUp State
	std::string Type;
	GLfloat     Duration;
	GLboolean   Activated;

	// Constructor
	PowerUp(std::string type, glm::vec3 color, GLfloat duration,
		glm::vec2 position, Texture2D texture)
		: GameObject(position,
		             POWERUP_BASE_SIZE * Scale,
		             texture,
		             color,
		             POWERUP_BASE_VELOCITY * Scale),
		Type(type), Duration(duration), Activated()
	{ }

	// Configure global scale
	static void SetScale(GLfloat scale) { Scale = scale; }
};
