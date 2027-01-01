// Copyright © 2024 Steve Lhomme.
// SPDX-License-Identifier: ISC

#include <ebml/EbmlHead.h>
#include <ebml/EbmlMaster.h>
#include <ebml/EbmlStream.h>
#include <ebml/MemIOCallback.h>

class EOFMarkerIOCallback : public libebml::MemIOCallback {
public:
    std::size_t read(void *buffer, std::size_t size) override
    {
        if (getFilePointer() >= GetDataBufferSize()) {
            // A caller must ignore buffer contents when read() returns zero.
            if (buffer != nullptr && size != 0)
                *static_cast<unsigned char *>(buffer) = 0xaa;
            return 0;
        }
        return MemIOCallback::read(buffer, size);
    }
};

int main(int /*argc*/, char** /*argv*/)
{
    ///// Writing test
    libebml::MemIOCallback Ebml_file;
    libebml::EbmlHead TestHead;

    libebml::EDocType & MyDocType = libebml::GetChild<libebml::EDocType>(TestHead);
    MyDocType.SetValue("webm");

    libebml::EDocTypeVersion & MyDocTypeVer = libebml::GetChild<libebml::EDocTypeVersion>(TestHead);
    MyDocTypeVer.SetValue(1);

    libebml::GetChild<libebml::EMaxSizeLength>(TestHead).SetValue(7);

    auto length = TestHead.Render(Ebml_file, libebml::EbmlElement::WriteAll);
    if (length != 36)
        return 1;

    ///// Reading test
    Ebml_file.setFilePointer(0);
    libebml::EbmlStream aStream(Ebml_file);
    libebml::EbmlElement * ElementLevel0;

    // find the EBML head in the file
    ElementLevel0 = aStream.FindNextID(EBML_INFO(libebml::EbmlHead), 0xFFFFFFFFL);
    if (ElementLevel0 == nullptr)
        return 1;

    if (ElementLevel0->GetClassId() != EBML_ID(libebml::EbmlHead))
        return 1;

    libebml::EbmlHead &ReadHead = static_cast<libebml::EbmlHead &>(*ElementLevel0);

    int upper = 0;
    ElementLevel0 = nullptr;
    ReadHead.Read(aStream, EBML_CONTEXT(&ReadHead), upper, ElementLevel0, false);
    if (ElementLevel0 != nullptr)
        return 1;

    if (upper != 0)
        return 1;

    if (!ReadHead.VerifyChecksum())
        return 1;

    libebml::EDocType & ReadDocType = libebml::GetChild<libebml::EDocType>(ReadHead);
    const std::string & DocTypeStr = static_cast<const std::string &>(ReadDocType);
    if (DocTypeStr != "webm")
        return 1;

    auto & ReadReadVersion = libebml::GetChild<const libebml::EDocTypeReadVersion>(ReadHead);
    if (static_cast<std::uint64_t>(ReadReadVersion) != 1)
        return 1;

    auto & ReadMaxLength = libebml::GetChild<const libebml::EMaxSizeLength>(ReadHead);
    if (static_cast<std::uint64_t>(ReadMaxLength) != 7)
        return 1;

    // The file ends immediately after its EBML header ID, before the size.
    EOFMarkerIOCallback truncated;
    const unsigned char id[] = {0x1a, 0x45, 0xdf, 0xa3};
    if (truncated.write(id, sizeof(id)) != sizeof(id))
        return 1;
    truncated.setFilePointer(0);
    libebml::EbmlStream truncated_stream(truncated);
    auto *unexpected = truncated_stream.FindNextID(EBML_INFO(libebml::EbmlHead), 0xFFFFFFFFL);
    if (unexpected != nullptr) {
        delete unexpected;
        return 1;
    }

    return 0;
}
