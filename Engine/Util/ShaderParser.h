#pragma once
#include <stdint.h>
#include <vector>
#include <list>
#include <string>
#include <unordered_map>

typedef void (*ShaderParserStateFunc)(void*);
typedef void (*ShaderParserTokStateFunc)(void*);
typedef bool (*ShaderParserGetNxtFunc)(void*);

enum class ShaderType { NONE, VERT, FRAG, COMPUTE };

struct ShaderParserUniformData {
	std::string name		 = "";
	std::string type		 = "";
	std::string defaultValue = "";
	int			location	 = -1;
};
struct ShaderParserPragDirInfo {
    uint32_t pos  = 0;
    uint16_t len  = 1;
    ShaderParserPragDirInfo() {}
    ShaderParserPragDirInfo(uint32_t p, uint16_t l) { pos = p; len = l;}
};

struct ShaderParserTypeLoc {
    ShaderType   type   = ShaderType::NONE;
    std::string* txt    = 0;
    uint32_t     loc    = 0;
    ShaderParserTypeLoc() {}
    ShaderParserTypeLoc(ShaderType tp, std::string* text, uint32_t location) { type = tp; txt = text; loc = location;}
};

class ShaderParser {
  public:
	char							 c;
	char							 lc;
	std::list<std::string>			     tokens;
	std::list<std::string>::iterator     tokenIter;
    uint32_t                             tokenIndex;
	std::string*					     ltoken;
	std::string						     curToken;
	std::string*					     curShaderTxt;
    bool                                 preProcDir;
	ShaderType						     curType;
	const char*						     cPtr;
    const char*                          path;

	bool macroNxt;
	bool noWhiteSpace;
	bool dontInc;
	int	 scope;
	int	 scope2;

	void* file;

	ShaderParserStateFunc	 func;
	ShaderParserTokStateFunc tokenFunc;
	ShaderParserGetNxtFunc	 getNext;

	std::unordered_map<std::string, std::string>			 constants;
	std::unordered_map<std::string, ShaderParserUniformData> uniformsData;
    std::vector<ShaderParserPragDirInfo>                     prgmaInfo;
    std::vector<ShaderParserTypeLoc>                         locs;                          
	std::string												 vert		   = "";
	std::string												 frag		   = "";
	std::string												 comp		   = "";
    std::string                                              unknw         = "";
	std::string												 shaderVersion = "";
	std::vector<uint16_t>									 enabledAtts;

    std::string forceVersion[2]                                            = {"",""};
    bool        forceStandardVertexShader                                  = 0;

	ShaderParser();
	bool PushToken();
	void PopToken();
	void Tokenize();
    void PreprocessTokens();
	void ProcessTokens();
	void PostProcessTokens();
    void FillShaderText();
    void PostProcessPlainShaderText();
	void _Parse();
	void Parse(const char* src);
	void ParseFromPath(const char* path);
	void ParseFromPathBasic(const char* path);
	bool GetNext();
	void Reset();
	void AddCnst(const char* id, const char* value);
	void ClearCnsts();

	void OutputData();
    void OutputTokens(int n);
    void OutputPrgmaInfo();

	inline const std::string&											   GetVertTxt() const { return vert; }
	inline const std::string&											   GetFragTxt() const { return frag; }
	inline const std::string&											   GetComputeTxt() const { return comp; }
	inline const std::vector<uint16_t>&									   GetEnabledAtts() const { return enabledAtts; }
	inline const std::unordered_map<std::string, ShaderParserUniformData>& GetUniforms() const { return uniformsData; }
	inline const std::string&											   GetShaderVersion() const { return shaderVersion; }
};
