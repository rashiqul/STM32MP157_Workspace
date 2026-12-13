#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include "rproc/rproc.h"

TEST(RprocState, ParsesKernelNames)
{
    EXPECT_EQ(rproc_state_parse("offline"), RPROC_STATE_OFFLINE);
    EXPECT_EQ(rproc_state_parse("running\n"), RPROC_STATE_RUNNING);
    EXPECT_EQ(rproc_state_parse("crashed \r\n"), RPROC_STATE_CRASHED);
    EXPECT_EQ(rproc_state_parse("detached"), RPROC_STATE_DETACHED);
}

TEST(RprocState, RejectsUnknownText)
{
    EXPECT_EQ(rproc_state_parse(nullptr), RPROC_STATE_UNKNOWN);
    EXPECT_EQ(rproc_state_parse(""), RPROC_STATE_UNKNOWN);
    EXPECT_EQ(rproc_state_parse("run"), RPROC_STATE_UNKNOWN);
    EXPECT_EQ(rproc_state_parse("runningx"), RPROC_STATE_UNKNOWN);
    EXPECT_EQ(rproc_state_parse("unknown"), RPROC_STATE_UNKNOWN);
}

TEST(RprocState, NamesRoundTrip)
{
    for (int s = RPROC_STATE_OFFLINE; s <= RPROC_STATE_DETACHED; s++) {
        const auto state = static_cast<rproc_state_t>(s);
        EXPECT_EQ(rproc_state_parse(rproc_state_name(state)), state);
    }
    EXPECT_STREQ(rproc_state_name(static_cast<rproc_state_t>(99)), "unknown");
}

class RprocSysfs : public ::testing::Test {
protected:
    void SetUp() override
    {
        char tmpl[] = "/tmp/rproc-test-XXXXXX";
        ASSERT_NE(mkdtemp(tmpl), nullptr);
        dir_ = tmpl;
    }
    void TearDown() override
    {
        std::remove((dir_ + "/state").c_str());
        std::remove((dir_ + "/firmware").c_str());
        rmdir(dir_.c_str());
    }
    void write(const char *attr, const char *text)
    {
        FILE *f = std::fopen((dir_ + "/" + attr).c_str(), "w");
        ASSERT_NE(f, nullptr);
        std::fputs(text, f);
        std::fclose(f);
    }
    std::string dir_;
};

TEST_F(RprocSysfs, ReadsStateAndFirmware)
{
    write("state", "running\n");
    write("firmware", "blinky.elf\n");
    EXPECT_EQ(rproc_read_state(dir_.c_str()), RPROC_STATE_RUNNING);

    char fw[64];
    ASSERT_EQ(rproc_read_firmware(dir_.c_str(), fw, sizeof(fw)), 0);
    EXPECT_STREQ(fw, "blinky.elf");
}

TEST_F(RprocSysfs, MissingFilesAreErrors)
{
    char fw[16] = "x";
    EXPECT_EQ(rproc_read_state(dir_.c_str()), RPROC_STATE_UNKNOWN);
    EXPECT_EQ(rproc_read_firmware(dir_.c_str(), fw, sizeof(fw)), -1);
    EXPECT_STREQ(fw, "");
    EXPECT_EQ(rproc_read_firmware(nullptr, fw, sizeof(fw)), -1);
    EXPECT_EQ(rproc_read_firmware(dir_.c_str(), nullptr, 0), -1);
}

TEST_F(RprocSysfs, EmptyFileIsError)
{
    write("firmware", "");
    char fw[16];
    EXPECT_EQ(rproc_read_firmware(dir_.c_str(), fw, sizeof(fw)), -1);
    EXPECT_EQ(rproc_read_state(dir_.c_str()), RPROC_STATE_UNKNOWN);
}
