module vui.material3.showcase;
import :pages.inputs.component_search;
import vui.compose;
import rstd;
using namespace rstd::prelude;

namespace showcase::search {
auto lower(ref<str> value) -> String {
    auto text = String::make(value);
    text.as_mut_str().make_ascii_lowercase();
    return text;
}

auto Entry::matches(ref<str> needle) const -> bool {
    return needle->is_empty() || lower(name).as_str()->contains(needle) || lower(detail).as_str()->contains(needle);
}

namespace {
auto lookup(String query, bool simulate_failure, vui::UiSender<Results> sender) -> rstd::async::coro<void> {
    using rstd::async::sleep;
    using rstd::time::Duration;
    co_await sleep(Duration::from_millis(u64(200)));
    if (!sender.current())
        co_return;
    Results results { simulate_failure ? Status::Failed : Status::Ready };
    if (!simulate_failure)
        for (unsigned i {}; i < sizeof(components) / sizeof(*components); ++i)
            results.matches[i] = components[i].matches(query.as_str());

    while (sender.current()) {
        auto sent = sender.try_send(results);
        if (sent.is_ok()) {
            auto wake = sent->wake;
            while (wake == Some(vui::FrameWakeResult::Failed) && sender.current()) {
                co_await sleep(Duration::from_millis(u64(16)));
                wake = sender.request_wake();
            }
            co_return;
        }
        if (sent.unwrap_err().error != vui::UiSendError::Full)
            co_return;
        co_await sleep(Duration::from_millis(u64(16)));
    }
}
} // namespace

auto ComponentSearch::start(String query, bool simulate_failure, vui::UiSender<Results> sender) -> vui::compose::EffectLease {
    if (!runtime_) {
        auto created = rstd::async::RuntimeBuilder::multi_thread().worker_threads(usize(1)).enable_time().build();
        if (created.is_err()) {
            if (sender.try_send({ Status::Failed }).is_err())
                vui::compose::fail(vui::compose::ComposeError(vui::compose::ComposeStage::Effect, Some(vui::UiError::Limit)));
            return {};
        }
        runtime_ = Some(created.unwrap());
    }
    auto task = runtime_->spawn(lookup(rstd::move(query), simulate_failure, rstd::move(sender)));
    return vui::compose::EffectLease([task = rstd::move(task)]() mutable {
        task.abort();
    });
}
} // namespace showcase::search
