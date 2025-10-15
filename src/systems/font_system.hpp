#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs.hpp"
#include <array>
#include <map>

// Include FreeType headers
#include <ft2build.h>
#include FT_FREETYPE_H

// Font system for managing text rendering with FreeType
class FontSystem {
public:
    // Font character data for FreeType rendered characters
    struct Character {
        GLuint texture_id;   // OpenGL texture ID for this character
        vec2 size;          // Size of character glyph
        vec2 bearing;       // Bearing (offset from baseline)
        vec2 advance;       // Advance to next character
    };

    FontSystem();
    ~FontSystem();
    
    // Initialize the font system with FreeType
    bool init();
    
    // Load a font from file
    bool loadFont(const std::string& font_path, int font_size);
    
    // Get character data for a specific character
    const Character& getCharacter(char c);
    
    // Calculate text dimensions
    vec2 getTextSize(const std::string& text, float scale) const;
                           
    // Create geometry for entire text string
    void createTextGeometry(const std::string& text, vec2 position, float scale, bool centered,
                          std::vector<TexturedVertex>& vertices, 
                          std::vector<uint16_t>& indices);

private:
    FT_Library ft_library;
    FT_Face ft_face;
    std::map<char, Character> characters; // Character cache
    
    // Generate character texture and data
    Character generateCharacter(char c);
};
