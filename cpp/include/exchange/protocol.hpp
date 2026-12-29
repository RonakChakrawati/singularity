#pragma once

#include "exchange/matching_engine.hpp"
#include "exchange/simple_json.hpp"

#include <cstdint>
#include <map>
#include <string>

namespace exchange {

// A response batch maps each live connection to the newline-delimited output
// that must be written to it. Keeping routing here makes the TCP loop small
// and lets protocol tests exercise ownership and broadcast ordering directly.
using ResponseBatch = std::map<int, std::string>;

class ProtocolHandler {
public:
    void add_connection(int connection_id);
    void remove_connection(int connection_id);
    ResponseBatch handle_line(const std::string& line, int connection_id);

private:
    struct ClientSession {
        int owner_id = 0;
        std::string client_key;
        bool registered = false;
    };

    MatchingEngine engine_;
    std::map<int, ClientSession> connections_;
    std::map<std::string, int> client_connections_;
    std::map<std::string, int> client_owner_ids_;
    std::uint64_t sequence_ = 0;
    int next_owner_id_ = 1;
    int tick_size_ = 1;
    int last_trade_price_ = 0;
    bool has_last_trade_ = false;

    ResponseBatch reject(int connection_id, std::uint64_t sequence,
                         RejectReason reason, int order_id = 0,
                         const std::string& message = "") const;
    std::string book_update(std::uint64_t sequence) const;
    void append_book_update(ResponseBatch& batch, std::uint64_t sequence) const;
    bool register_client(int connection_id, const std::string& key,
                         int& owner_id, RejectReason& reason);
    bool owner_for_request(int connection_id, const std::map<std::string,
                           simple_json::Value>& request, int& owner_id,
                           RejectReason& reason);
};

}  // namespace exchange
