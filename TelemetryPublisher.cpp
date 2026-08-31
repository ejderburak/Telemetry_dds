#include <chrono>
#include <cmath>
#include <csignal>
#include <iostream>
#include <thread>

#include <fastdds/dds/domain/DomainParticipant.hpp>
#include <fastdds/dds/domain/DomainParticipantFactory.hpp>
#include <fastdds/dds/publisher/DataWriter.hpp>
#include <fastdds/dds/publisher/DataWriterListener.hpp>
#include <fastdds/dds/publisher/Publisher.hpp>
#include <fastdds/dds/topic/TypeSupport.hpp>

#include "Telemetry.h"
#include "TelemetryPubSubTypes.h"

using namespace eprosima::fastdds::dds;

static volatile bool g_running = true;

class TelemetryPublisher
{
public:
    bool init()
    {
        // 1. DomainParticipant (domain id = 0)
        DomainParticipantQos participantQos;
        participantQos.name("TelemetryPublisherParticipant");
        participant_ = DomainParticipantFactory::get_instance()
                           ->create_participant(0, participantQos);
        if (participant_ == nullptr) return false;

        // 2. Tipi kaydet
        type_ = TypeSupport(new TelemetryPubSubType());
        type_.register_type(participant_);

        // 3. Topic
        topic_ = participant_->create_topic("SubmarineTelemetry",
                                            type_.get_type_name(),
                                            TOPIC_QOS_DEFAULT);
        if (topic_ == nullptr) return false;

        // 4. Publisher
        publisher_ = participant_->create_publisher(PUBLISHER_QOS_DEFAULT);
        if (publisher_ == nullptr) return false;

        // 5. DataWriter
        writer_ = publisher_->create_datawriter(topic_, DATAWRITER_QOS_DEFAULT, &listener_);
        if (writer_ == nullptr) return false;

        std::cout << "Publisher hazir, veri yayinlaniyor..." << std::endl;
        return true;
    }

    void run()
    {
        int tick = 0;
        while (g_running)
        {
            // dummy degerler (sinuzoidal, yumusak degisim)
            telemetry_.roll(20.0 * std::sin(tick * 0.05));
            telemetry_.pitch(15.0 * std::sin(tick * 0.03 + 1.0));
            telemetry_.yaw(std::fmod(tick * 0.5, 360.0));

            writer_->write(&telemetry_);

            std::cout << "roll: " << telemetry_.roll()
                      << " | pitch: " << telemetry_.pitch()
                      << " | yaw: " << telemetry_.yaw() << std::endl;

            ++tick;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    ~TelemetryPublisher()
    {
        if (writer_ != nullptr) publisher_->delete_datawriter(writer_);
        if (publisher_ != nullptr) participant_->delete_publisher(publisher_);
        if (topic_ != nullptr) participant_->delete_topic(topic_);
        if (participant_ != nullptr)
            DomainParticipantFactory::get_instance()->delete_participant(participant_);
    }

private:
    class PubListener : public DataWriterListener
    {
    public:
        void on_publication_matched(DataWriter*, const PublicationMatchedStatus& info) override
        {
            if (info.current_count_change == 1)
                std::cout << "Subscriber baglandi. Toplam: " << info.total_count << std::endl;
            else if (info.current_count_change == -1)
                std::cout << "Subscriber ayrildi. Toplam: " << info.total_count << std::endl;
        }
    } listener_;

    Telemetry telemetry_;
    DomainParticipant* participant_ = nullptr;
    Publisher* publisher_ = nullptr;
    Topic* topic_ = nullptr;
    DataWriter* writer_ = nullptr;
    TypeSupport type_;
};

int main()
{
    std::signal(SIGINT, [](int){ g_running = false; });

    TelemetryPublisher pub;
    if (!pub.init())
    {
        std::cerr << "Publisher baslatilamadi!" << std::endl;
        return 1;
    }
    pub.run();
    return 0;
}