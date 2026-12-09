#include "DatasetV1.h"
#include <cmath>
#include <gtest/gtest.h>

TEST (DatasetReaderWriter, DatasetRoundTrip)
{
    rs::io::DatasetWriter wr;
    rs::DatasetMetadata dm;
    rs::FrameRecord fr_write, fr_read;
    rs::ScanEvent se;
    std::vector<rs::ScanEvent> vec_se;
    std::string err;

    const auto dir = std::filesystem::path(RS_TEST_DATA_DIR) / "SampleTest";
    std::filesystem::remove_all(dir);

    wr.open(dir, dm, err);
    
    for(std::size_t i = 1; i < 5; ++i)
    {
        fr_write.sequence = i;
        fr_write.timestampNs = i * 1e6;
        cv::Mat img = cv::Mat(64, 48, CV_8UC1, cv::Scalar(i));
        fr_write.image = img;
        wr.writeFrame(fr_write, err);
    }
    
    se.sequence = 1;
    se.deviceTimestampUs = 500;
    se.hostReceiptTimestampNs = 1e6;
    se.type = "BUTTON_PRESSED";
    se.value = 1;
    wr.writeEvent(se, err);

    wr.close(err);

    rs::io::DatasetReader dr;

    ASSERT_TRUE(dr.open(dir, err));

    EXPECT_EQ(dr.metadata().frameCount, 4);
    EXPECT_EQ(dr.metadata().cameraWidth, 48);
    EXPECT_EQ(dr.metadata().cameraHeight, 64);

    dr.readFrame(2, fr_read, err);
    EXPECT_EQ(static_cast<int>(fr_read.image.at<uchar>(1,1)), 2);
    EXPECT_EQ(fr_read.timestampNs, 2e6);

    dr.readEvents(vec_se, err);
    EXPECT_EQ(vec_se.size(), 1);
    EXPECT_EQ(vec_se[0].sequence, 1);
    EXPECT_EQ(vec_se[0].type, "BUTTON_PRESSED");
}

TEST (DatasetReaderWriter, RefusesOverwrite)
{
    rs::io::DatasetWriter wr_1, wr_2;
    rs::DatasetMetadata dm;
    
    std::string err_1;
    std::string err_2;

    const auto dir = std::filesystem::temp_directory_path() / "RoomScan_SampleTest.yml";
    std::filesystem::remove_all(dir);
    ASSERT_TRUE(wr_1.open(dir, dm, err_1)) << err_1;
    EXPECT_FALSE(wr_2.open(dir, dm, err_2));
    EXPECT_FALSE(err_2.empty());
}