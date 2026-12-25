#pragma once
#include <vector>
#include <SFML/OpenGL.hpp>
#include "3D/Quaternion.hpp"
#include "3D/Vertex3D.hpp"
#include "3D/Skeleton3D.hpp"
#include "TexturesManager.hpp"

namespace Anubis {

	struct MeshGeometry {
		GLuint _vertexArray = 0;
		GLuint _vertexBuffer = 0;
		GLuint _indexBuffer = 0;
		GLsizei _indexCount = 0;

		// Local-space bounding box of the vertices (for culling).
		sf::Vector3f _boundsMin = sf::Vector3f(0.f, 0.f, 0.f);
		sf::Vector3f _boundsMax = sf::Vector3f(0.f, 0.f, 0.f);
		bool _hasBounds = false;
		float _radius = 0.f;

		MeshGeometry() = default;
		MeshGeometry(const MeshGeometry&) = delete;
		MeshGeometry& operator=(const MeshGeometry&) = delete;
		~MeshGeometry();
	};

	class Mesh3D {
	public:

		std::shared_ptr<Texture> _texture;

		std::shared_ptr<MeshGeometry> _geometry;

		int _nodeIndex = -1;

		GLuint _jointBuffer = 0;
		GLuint _jointTexture = 0;
		std::size_t _gpuJointCount = 0;

		Mesh3D();
		Mesh3D(const Mesh3D& other);
		Mesh3D& operator=(const Mesh3D& other);
		~Mesh3D();

		void setTexture(std::shared_ptr<Texture> texture);
		bool uploadJointMatrices(std::vector<Matrix4>& matrices);
		void uploadToGPU(std::vector<Vertex3D>& vertices, std::vector<std::uint32_t>& indices);

		bool isOutsideView(GLfloat* modelView, GLfloat* projection);
	};

	// generate cube
	std::shared_ptr<Mesh3D> generateCube(float size);
	std::shared_ptr<Mesh3D> generateCube(sf::Vector3f size);

	// generate grass mesh
	void addGrassBlade(std::vector<Vertex3D>& vertices, std::vector<std::uint32_t>& indices, sf::Vector3f position, float height, float bendAngle, float bend, float width, float u, int parts);
	std::shared_ptr<Texture> generateGrassTexture(sf::Color bottomColor, sf::Color topColor);

	// generate reed mesh
	void addReed(std::vector<Vertex3D>& vertices, std::vector<std::uint32_t>& indices, std::vector<Vertex3D>& headVertices, std::vector<std::uint32_t>& headIndices, sf::Vector3f position, sf::Vector2f worldPosition, float height, float width, float bend, int seed);
	std::shared_ptr<Texture> generateReedTexture(sf::Color bottomColor, sf::Color topColor);
	void addReedHead(std::vector<Vertex3D>& vertices, std::vector<std::uint32_t>& indices, sf::Vector3f position, float height, float bendAngle, float bend, float radius, float u);
	std::shared_ptr<Texture> generateReedHeadTexture();
}