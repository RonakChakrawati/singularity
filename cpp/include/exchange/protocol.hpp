#pragma once

#include "exchange/matching_engine.hpp"
#include "exchange/simple_json.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace exchange {

// Contract 2 v1 (Starter Pack docs/contract2_v1.md + docs/schemas/):
// - inbound: new_order{client_id,side:buy|sell,price?,qty,order_type?},
//            cancel{order_id}, reset{tick? 1|5|10}
// - outbound per inbound message, in order: ack to sender, fills (incoming
//   order's fill first, then resting order's), cancelled for a market
//   remainder, then one book_update{seq,bids,asks,last_trade} to every
//   connected client (top-5 levels). Malformed lines get
//   {"type":"error","reason":"malformed"} to sender, then book_update to all.
// - seq increments on every book_update; reset answers book_update seq 0
//   only. Engine assigns order_ids; client_id is per-connection unique.
using ResponseBatch = std::map<int, std::string>;

class ProtocolHandler {
public:
    void add_connection(int connection_id);
    void remove_connection(int connection_id);
    ResponseBatch handle_line(const std::string& line, int connection_id);

private:
    struct ConnectionState {
        int owner_id = 0;                  // 0 until first accepted order on this connection
        std::set<std::string> client_ids;  // client_ids seen on this connection since reset
    };

    MatchingEngine engine_;
    std::map<int, ConnectionState> connections_;
    std::set<int> issued_order_ids_;  // every order_id handed out since reset
    std::uint64_t seq_ = 0;
    int next_owner_id_ = 1;
    int next_order_id_ = 1;
    int tick_size_ = 1;
    int last_trade_price_ = 0;
    bool has_last_trade_ = false;

    std::string book_update_line() const;
    void append_book_update(ResponseBatch& batch) const;
    ResponseBatch malformed(int connection_id);
    ResponseBatch reject_new_order(int connection_id, const std::string& client_id,
                                   const char* reason);
    ResponseBatch reject_cancel(int connection_id, int order_id, const char* reason);
};

}  // namespace exchange
