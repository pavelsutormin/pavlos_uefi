#include <efi.h>
#include <efilib.h>

#define KERNEL_FILENAME L"\\kernel.bin"
#define KERNEL_LOAD_ADDRESS 0x100000

typedef struct {
    UINT64 FramebufferBase;
    UINT64 FramebufferSize;
    UINT32 Width;
    UINT32 Height;
    UINT32 Stride;
} KernelArgs;

EFI_STATUS SetupGraphics(EFI_SYSTEM_TABLE *SystemTable, KernelArgs *OutKernelArgs) {
    EFI_STATUS Status;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *Gop;
    EFI_GUID GopGuid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    Status = uefi_call_wrapper(SystemTable->BootServices->LocateProtocol, 3, &GopGuid, NULL, (void**)&Gop);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to locate GraphicsOutputProtocol\n");
        return Status;
    }
    UINT32 TargetWidth = 640;
    UINT32 TargetHeight = 480;
    UINT32 ModeIndex;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    UINTN SizeOfInfo;
    BOOLEAN ModeFound = FALSE;
    for (ModeIndex = 0; ModeIndex < Gop->Mode->MaxMode; ModeIndex++) {
        Status = uefi_call_wrapper(Gop->QueryMode, 4, Gop, ModeIndex, &SizeOfInfo, &Info);
        if (EFI_ERROR(Status)) continue;
        if (Info->HorizontalResolution == TargetWidth && Info->VerticalResolution == TargetHeight) {
            Status = uefi_call_wrapper(Gop->SetMode, 2, Gop, ModeIndex);
            if (!EFI_ERROR(Status)) {
                ModeFound = TRUE;
                break;
            }
        }
    }
    if (!ModeFound) {
        Print(L"Error: failed to find target resolution; using the default\n");
    }
    OutKernelArgs->FramebufferBase = Gop->Mode->FrameBufferBase;
    OutKernelArgs->FramebufferSize = Gop->Mode->FrameBufferSize;
    OutKernelArgs->Width = Gop->Mode->Info->HorizontalResolution;
    OutKernelArgs->Height = Gop->Mode->Info->VerticalResolution;
    OutKernelArgs->Stride = Gop->Mode->Info->PixelsPerScanLine;
    return EFI_SUCCESS;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    InitializeLib(ImageHandle, SystemTable);
    EFI_STATUS Status;
    EFI_LOADED_IMAGE_PROTOCOL *LoadedImage;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *FileSystem;
    EFI_FILE_PROTOCOL *RootDirectory;
    EFI_FILE_PROTOCOL *KernelFile;
    KernelArgs OutKernelArgs;
    Status = SetupGraphics(SystemTable, &OutKernelArgs);
    if (EFI_ERROR(Status)) {
        Print(L"Warning: no display found\n");
    }
    Status = uefi_call_wrapper(SystemTable->BootServices->HandleProtocol, 3, ImageHandle, &LoadedImageProtocol, (void**)&LoadedImage);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to locate LoadedImageProtocol\n");
        return Status;
    }
    Status = uefi_call_wrapper(SystemTable->BootServices->HandleProtocol, 3, LoadedImage->DeviceHandle, &FileSystemProtocol, (void**)&FileSystem);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to locate FileSystemProtocol\n");
        return Status;
    }
    Status = uefi_call_wrapper(FileSystem->OpenVolume, 2, FileSystem, &RootDirectory);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to open root volume\n");
        return Status;
    }
    Status = uefi_call_wrapper(RootDirectory->Open, 5, RootDirectory, &KernelFile, KERNEL_FILENAME, EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(Status)) {
        Print(L"Error: kernel.bin not found\n");
        return Status;
    }
    UINTN FileInfoSize = sizeof(EFI_FILE_INFO) + 128;
    UINT8 FileInfoBuffer[sizeof(EFI_FILE_INFO) + 128];
    EFI_FILE_INFO *FileInfo = (EFI_FILE_INFO *)FileInfoBuffer;
    Status = uefi_call_wrapper(KernelFile->GetInfo, 4, KernelFile, &GenericFileInfo, &FileInfoSize, FileInfo);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to get kernel file information\n");
        return Status;
    }
    UINTN KernelSize = FileInfo->FileSize;
    EFI_PHYSICAL_ADDRESS KernelBase = KERNEL_LOAD_ADDRESS;
    UINTN PagesNeeded = (KernelSize + 4095) / 4096;
    Status = uefi_call_wrapper(SystemTable->BootServices->AllocatePages, 4, AllocateAddress, EfiLoaderData, PagesNeeded, &KernelBase);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to allocate memory at target address\n");
        return Status;
    }
    Status = uefi_call_wrapper(KernelFile->Read, 3, KernelFile, &KernelSize, (void*)KernelBase);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to read kernel file into memory\n");
        return Status;
    }
    uefi_call_wrapper(KernelFile->Close, 1, KernelFile);
    Print(L"Kernel loaded\n");
    UINTN MemoryMapSize = 0;
    EFI_MEMORY_DESCRIPTOR *MemoryMap = NULL;
    UINTN MapKey;
    UINTN DescriptorSize;
    UINT32 DescriptorVersion;
    uefi_call_wrapper(SystemTable->BootServices->GetMemoryMap, 5, &MemoryMapSize, NULL, &MapKey, &DescriptorSize, &DescriptorVersion);
    MemoryMapSize += 2 * DescriptorSize;
    Status = uefi_call_wrapper(SystemTable->BootServices->AllocatePool, 3, EfiLoaderData, MemoryMapSize, (void**)&MemoryMap);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to allocate memory for map\n");
        return Status;
    }
    Status = uefi_call_wrapper(SystemTable->BootServices->GetMemoryMap, 5, &MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, &DescriptorVersion);
    if (EFI_ERROR(Status)) {
        Print(L"Error: failed to retrieve final memory map\n");
        return Status;
    }
    Status = uefi_call_wrapper(SystemTable->BootServices->ExitBootServices, 2, ImageHandle, MapKey);
    if (EFI_ERROR(Status)) {
        uefi_call_wrapper(SystemTable->BootServices->GetMemoryMap, 5, &MemoryMapSize, MemoryMap, &MapKey, &DescriptorSize, &DescriptorVersion);
        Status = uefi_call_wrapper(SystemTable->BootServices->ExitBootServices, 2, ImageHandle, MapKey);
        if (EFI_ERROR(Status)) {
            while(1);
        }
    }
    void (*KernelEntry)(KernelArgs*) = (void (*)(KernelArgs*))KernelBase;
    __asm__ __volatile__ ("cli");
    KernelEntry(&OutKernelArgs);
    while (1);
    return EFI_SUCCESS;
}