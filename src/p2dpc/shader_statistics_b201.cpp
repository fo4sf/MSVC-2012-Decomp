// build: /GS /Zc:wchar_t- /EHs-c-
// Prints what the D3D compiler knows about a compiled shader: resources, registers and instruction counts.
struct _GUID;
extern "C" const _GUID IID_ID3D11ShaderReflection;

struct ID3D10Blob {
    virtual long __stdcall QueryInterface(const _GUID &, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual void *__stdcall GetBufferPointer() = 0;
    virtual unsigned long __stdcall GetBufferSize() = 0;
};

// The interfaces and records of the shader reflection API, as its documentation gives them.
enum D3D_FEATURE_LEVEL { D3D_FEATURE_LEVEL_11_0 = 0xb000, D3D_FEATURE_LEVEL_11_1 = 0xb100 };
enum D3D_SHADER_INPUT_TYPE {
    D3D_SIT_CBUFFER = 0, D3D_SIT_TEXTURE = 2, D3D_SIT_UAV_RWTYPED = 4, D3D_SIT_BYTEADDRESS = 7,
};
enum {
    D3D_SHADER_REQUIRES_DOUBLES = 1, D3D_SHADER_REQUIRES_64_UAVS = 8,
    D3D_SHADER_REQUIRES_11_1_DOUBLE_EXTENSIONS = 0x20,
};

struct D3D11_SHADER_DESC {
    unsigned Version;
    const char *Creator;
    unsigned Flags;
    unsigned ConstantBuffers;
    unsigned BoundResources;                        // 0x10
    unsigned InputParameters;
    unsigned OutputParameters;
    unsigned InstructionCount;
    unsigned TempRegisterCount;                     // 0x20
    unsigned TempArrayCount;
    unsigned DefCount;
    unsigned DclCount;
    unsigned TextureNormalInstructions;             // 0x30
    unsigned TextureLoadInstructions;
    unsigned TextureCompInstructions;
    unsigned TextureBiasInstructions;
    unsigned TextureGradientInstructions;           // 0x40
    unsigned FloatInstructionCount;
    unsigned IntInstructionCount;
    unsigned UintInstructionCount;
    unsigned StaticFlowControlCount;                // 0x50
    unsigned DynamicFlowControlCount;
    unsigned MacroInstructionCount;
    unsigned ArrayInstructionCount;
    unsigned CutInstructionCount;                   // 0x60
    unsigned EmitInstructionCount;
    int GSOutputTopology;
    unsigned GSMaxOutputVertexCount;
    int InputPrimitive;                             // 0x70
    unsigned PatchConstantParameters;
    unsigned cGSInstanceCount;
    unsigned cControlPoints;
    int HSOutputPrimitive;                          // 0x80
    int HSPartitioning;
    int TessellatorDomain;
    unsigned cBarrierInstructions;
    unsigned cInterlockedInstructions;              // 0x90
    unsigned cTextureStoreInstructions;
};
struct D3D11_SHADER_BUFFER_DESC {
    const char *Name;
    int Type;
    unsigned Variables;
    unsigned Size;
    unsigned uFlags;
};
struct D3D11_SHADER_INPUT_BIND_DESC {
    const char *Name;
    D3D_SHADER_INPUT_TYPE Type;
    unsigned BindPoint;
    unsigned BindCount;
    unsigned uFlags;
    int ReturnType;
    int Dimension;
    unsigned NumSamples;
};
struct ID3D11ShaderReflectionConstantBuffer {
    virtual long __stdcall GetDesc(D3D11_SHADER_BUFFER_DESC *) = 0;
};
struct ID3D11ShaderReflection {
    virtual long __stdcall QueryInterface(const _GUID &, void **) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual long __stdcall GetDesc(D3D11_SHADER_DESC *) = 0;                        // 0x0c
    virtual ID3D11ShaderReflectionConstantBuffer *__stdcall GetConstantBufferByIndex(unsigned) = 0;
    virtual ID3D11ShaderReflectionConstantBuffer *__stdcall GetConstantBufferByName(const char *) = 0;
    virtual long __stdcall GetResourceBindingDesc(unsigned, D3D11_SHADER_INPUT_BIND_DESC *) = 0;
    virtual long __stdcall GetInputParameterDesc(unsigned, void *) = 0;
    virtual long __stdcall GetOutputParameterDesc(unsigned, void *) = 0;            // 0x20
    virtual long __stdcall GetPatchConstantParameterDesc(unsigned, void *) = 0;
    virtual void *__stdcall GetVariableByName(const char *) = 0;
    virtual long __stdcall GetResourceBindingDescByName(const char *, D3D11_SHADER_INPUT_BIND_DESC *) = 0;
    virtual unsigned __stdcall GetMovInstructionCount() = 0;                        // 0x30
    virtual unsigned __stdcall GetMovcInstructionCount() = 0;
    virtual unsigned __stdcall GetConversionInstructionCount() = 0;
    virtual unsigned __stdcall GetBitwiseInstructionCount() = 0;
    virtual int __stdcall GetGSInputPrimitive() = 0;                                // 0x40
    virtual int __stdcall IsSampleFrequencyShader() = 0;
    virtual unsigned __stdcall GetNumInterfaceSlots() = 0;
    virtual long __stdcall GetMinFeatureLevel(D3D_FEATURE_LEVEL *) = 0;
    virtual unsigned __stdcall GetThreadGroupSize(unsigned *, unsigned *, unsigned *) = 0;  // 0x50
    virtual unsigned __int64 __stdcall GetRequiresFlags() = 0;
};

class rwlock { public: void Release(); };
extern rwlock *global_symtab_lock;
extern rwlock *DbLogOutputLock;
class AutoWriteLock {
    rwlock *lock;
    bool held;
public:
    AutoWriteLock(rwlock *, char *, int);
    ~AutoWriteLock() { if (held) lock->Release(); }
};

struct D3DCompilerHandle {
    void *module;
    void *compile;
    long (__stdcall *reflect)(const void *code, unsigned size, const _GUID &, ID3D11ShaderReflection **);
};
struct InitD3DCompilerHandle;
template<class T, rwlock *&Lock, class Init> class SingletonPtr {
    T value;
public:
    operator T();
};
extern SingletonPtr<D3DCompilerHandle *, global_symtab_lock, InitD3DCompilerHandle> d3dCompilerHandle;

struct ShaderInfo {
    char field_0[0x10];
    int groupSizeZ;                                 // 0x10
    int groupSizeY;
    int groupSizeX;
    int field_1c;
    int aliased;                                    // 0x20
};
ShaderInfo *sub_102342d0();                         // the stub that is compiled now

int __cdecl dbprint(const char *, ...);
int __cdecl dbprintw(unsigned short *const, ...);
void dbprint_flush();
unsigned short *GetDPCallSiteInfoStr();
template<unsigned N> int __cdecl sprintf_s(char (&)[N], const char *, ...);

// @ 0x1022cd10 forced conv ??B?$SingletonPtr@PAUD3DCompilerHandle@@$E?global_symtab_lock@@3PAVrwlock@@AUInitD3DCompilerHandle@@@@QAEPAUD3DCompilerHandle@@XZ dead=0; conv ??0AutoWriteLock@@QAE@PAVrwlock@@PADH@Z dead=2,3; frame align pad
extern "C" void sub_1022cd10(ID3D10Blob *code)
{
    ID3D11ShaderReflection *shader = 0;
    D3DCompilerHandle *compiler = d3dCompilerHandle;
    compiler->reflect(code->GetBufferPointer(), code->GetBufferSize(), IID_ID3D11ShaderReflection, &shader);
    D3D11_SHADER_DESC desc;
    shader->GetDesc(&desc);
    D3D_FEATURE_LEVEL level;
    shader->GetMinFeatureLevel(&level);
    unsigned __int64 requires = shader->GetRequiresFlags();

    unsigned readWriteBuffers = 0;
    unsigned readOnlyBuffers = 0;
    unsigned readOnlyTextures = 0;
    unsigned readWriteTextures = 0;
    unsigned constantBuffers = 0;
    D3D11_SHADER_BUFFER_DESC buffer;
    D3D11_SHADER_INPUT_BIND_DESC binding;
    for (unsigned i = 0; i < desc.BoundResources; i++) {
        shader->GetResourceBindingDesc(i, &binding);
        switch (binding.Type) {
        case D3D_SIT_CBUFFER:
            shader->GetConstantBufferByName(binding.Name)->GetDesc(&buffer);
            if (buffer.Type == 0)
                constantBuffers++;
            break;
        case D3D_SIT_TEXTURE:
            readOnlyTextures++;
            break;
        case D3D_SIT_UAV_RWTYPED:
            readWriteTextures++;
            break;
        case D3D_SIT_BYTEADDRESS:
            readOnlyBuffers++;
            break;
        default:
            readWriteBuffers++;
            break;
        }
    }

    {
        AutoWriteLock guard(DbLogOutputLock, 0, 0);
        dbprintw((unsigned short *)L"\nInformation for shader generated from the concurrency::parallel_for_each at %s:\n",
                 GetDPCallSiteInfoStr());
        dbprint("\tC++ AMP shader type: %s\n", sub_102342d0()->aliased ? "with aliasing support" : "no aliasing support");
        dbprint("\tThread group size (x, y, z): (%d, %d, %d)\n", sub_102342d0()->groupSizeZ, sub_102342d0()->groupSizeY,
                sub_102342d0()->groupSizeX);
        dbprint("\tMinimal feature level: %s\n",
                level == D3D_FEATURE_LEVEL_11_0 ? "D3D_FEATURE_LEVEL_11_0" : "D3D_FEATURE_LEVEL_11_1");
        if (requires != 0) {
            dbprint("\tRequires: ");
            int first = 1;
            if (requires & D3D_SHADER_REQUIRES_DOUBLES) {
                dbprint("D3D_SHADER_REQUIRES_DOUBLES ");
                first = 0;
            }
            if (requires & D3D_SHADER_REQUIRES_11_1_DOUBLE_EXTENSIONS) {
                if (!first)
                    dbprint("| ");
                dbprint("D3D_SHADER_REQUIRES_11_1_DOUBLE_EXTENSIONS ");
                first = 0;
            }
            if (requires & D3D_SHADER_REQUIRES_64_UAVS) {
                if (!first)
                    dbprint("| ");
                dbprint("D3D_SHADER_REQUIRES_64_UAVS ");
            }
            dbprint("\n");
        }
        if (constantBuffers > 2)
            dbprint("\tNumber of constant buffers: %d\n", constantBuffers - 1);
        for (unsigned i = 1; i < constantBuffers; i++) {
            char name[64];
            sprintf_s(name, "%s%u", "CB_", i);
            shader->GetConstantBufferByName(name)->GetDesc(&buffer);
            if (constantBuffers == 2)
                dbprint("\tConstant buffer size: %d bytes\n", buffer.Size);
            else
                dbprint("\t\tConstant buffer %d size: %d bytes\n", i - 1, buffer.Size);
        }
        dbprint("\tNumber of bound resources (buffers and textures): %d\n", desc.BoundResources - constantBuffers);
        dbprint("\t\tNumber of read only buffers: %d\n", readOnlyBuffers);
        dbprint("\t\tNumber of read and write buffers: %d\n", readWriteBuffers);
        dbprint("\t\tNumber of read only textures: %d\n", readOnlyTextures);
        dbprint("\t\tNumber of read and write textures: %d\n", readWriteTextures);
        dbprint("\tInstruction Count: %d\n", desc.InstructionCount);
        dbprint("\tNumber of temporary registers: %d\n", desc.TempRegisterCount);
        dbprint("\tNumber of temporary arrays: %d\n", desc.TempArrayCount);
        dbprint("\tNumber of buffer/texture load instructions: %d\n", desc.TextureLoadInstructions);
        dbprint("\tNumber of buffer/texture store instructions: %d\n", desc.cTextureStoreInstructions);
        dbprint("\tNumber of floating point arithmetic instructions: %d\n", desc.FloatInstructionCount);
        dbprint("\tNumber of signed integer arithmetic instructions: %d\n", desc.IntInstructionCount);
        dbprint("\tNumber of unsigned integer arithmetic instructions: %d\n", desc.UintInstructionCount);
        dbprint("\tNumber of static flow control instructions: %d\n", desc.StaticFlowControlCount);
        dbprint("\tNumber of dynamic flow control instructions: %d\n", desc.DynamicFlowControlCount);
        dbprint("\tNumber of macro instructions: %d\n", desc.MacroInstructionCount);
        dbprint("\tNumber of array instructions: %d\n", desc.ArrayInstructionCount);
        dbprint("\tNumber of barrier instructions: %d\n", desc.cBarrierInstructions);
        dbprint("\tNumber of interlocked instructions: %d\n", desc.cInterlockedInstructions);
        dbprint("\tNumber of bitwise instructions: %d\n", shader->GetBitwiseInstructionCount());
        dbprint("\tNumber of conversion instructions: %d\n", shader->GetConversionInstructionCount());
        dbprint("\tNumber of mov instructions: %d\n", shader->GetMovInstructionCount());
        dbprint("\tNumber of movc instructions: %d\n", shader->GetMovcInstructionCount());
        dbprint("\n");
        dbprint_flush();
    }
}
