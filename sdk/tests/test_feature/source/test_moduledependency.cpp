#include "utils.h"

namespace TestModuleDependency
{

static const char* g_base =
	"namespace base \n"
	"{ \n"
	"  int twice(int value, int extra = 1) { return value * 2 + extra; } \n"
	"  int twice(float value) { return int(value) * 2; } \n"
	"  int fail(int divisor) { return 1 / divisor; } \n"
	"} \n";

static const char* g_middle =
	"namespace middle \n"
	"{ \n"
	"  int four(int value) { return base::twice(base::twice(value, 0), 0); } \n"
	"} \n";

static const char* g_top =
	"using namespace base; \n"
	"namespace base { int thrice(int value) { return twice(value, value); } } \n"
	"void main() \n"
	"{ \n"
	"  assert(base::twice(3) == 7); \n"
	"  assert(twice(3, 4) == 10); \n"
	"  assert(twice(2.5f) == 4); \n"
	"  assert(base::thrice(5) == 15); \n"
	"  assert(middle::four(3) == 12); \n"
	"} \n"
	"void crash() { base::fail(0); } \n";

static int Build(asIScriptEngine* engine, const char* name, const char* code, asIScriptModule* first = 0, asIScriptModule* second = 0)
{
	asIScriptModule* mod = engine->GetModule(name, asGM_ALWAYS_CREATE);
	if (first && mod->AddDependency(first) < 0)
		return -1;
	if (second && mod->AddDependency(second) < 0)
		return -1;
	mod->AddScriptSection(name, code);
	return mod->Build();
}

bool Test()
{
	bool fail = false;
	CBufferedOutStream bout;
	asIScriptEngine* engine = asCreateScriptEngine();
	engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
	engine->RegisterGlobalFunction("void assert(bool)", asFUNCTION(Assert), asCALL_GENERIC);

	if (Build(engine, "base", g_base) < 0)
		TEST_FAILED;
	asIScriptModule* base = engine->GetModule("base");
	if (Build(engine, "middle", g_middle, base) < 0)
		TEST_FAILED;
	asIScriptModule* middle = engine->GetModule("middle");

	if (Build(engine, "top", g_top, base, middle) < 0)
		TEST_FAILED;
	asIScriptModule* top = engine->GetModule("top");
	if (ExecuteString(engine, "main()", top) != asEXECUTION_FINISHED)
		TEST_FAILED;
	if (top->GetFunctionCount() != 3)
		TEST_FAILED;

	asIScriptContext* ctx = engine->CreateContext();
	ctx->Prepare(top->GetFunctionByName("crash"));
	if (ctx->Execute() != asEXECUTION_EXCEPTION)
		TEST_FAILED;
	if (std::string(ctx->GetExceptionFunction()->GetModuleName()) != "base" || ctx->GetCallstackSize() != 2)
		TEST_FAILED;
	ctx->Release();

	if (bout.buffer != "")
	{
		PRINTF("%s", bout.buffer.c_str());
		TEST_FAILED;
	}

	// The dependency's own dependencies aren't visible
	bout.buffer = "";
	if (Build(engine, "indirect", "int f() { return base::twice(1); }", middle) >= 0)
		TEST_FAILED;
	if (bout.buffer.find("base") == std::string::npos)
	{
		PRINTF("%s", bout.buffer.c_str());
		TEST_FAILED;
	}

	// A function can't be declared again
	bout.buffer = "";
	if (Build(engine, "again", "namespace base { int twice(int value, int extra) { return 0; } }", base) >= 0)
		TEST_FAILED;
	if (bout.buffer.find("already exist") == std::string::npos)
	{
		PRINTF("%s", bout.buffer.c_str());
		TEST_FAILED;
	}

	if (top->AddDependency(0) != asINVALID_ARG || top->AddDependency(top) != asINVALID_ARG)
		TEST_FAILED;

	// A module is discarded before its dependencies
	top->Discard();
	middle->Discard();
	base->Discard();
	engine->ShutDownAndRelease();
	return fail;
}

}
