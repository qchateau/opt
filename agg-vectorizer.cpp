#include <cstdint>
#include <tuple>
#include <vector>

#include <boost/mp11.hpp>

namespace mp11 = boost::mp11;

template <
    typename T,
    typename U,
    std::size_t Size = mp11::mp_size<T>::value,
    std::size_t Pos = mp11::mp_find<T, U>::value>
using mp_erase_first = mp11::mp_erase_c<T, Pos, Pos == Size ? Size : Pos + 1>;

template <typename T0, typename T1, typename Remaining>
struct mp_merge_two_impl;

template <typename T0, typename T1, typename... T1s, typename Remaining>
    requires(mp11::mp_contains<Remaining, T1>::value)
struct mp_merge_two_impl<T0, std::tuple<T1, T1s...>, Remaining> {
    using type =
        typename mp_merge_two_impl<T0, std::tuple<T1s...>, mp_erase_first<Remaining, T1>>::type;
};

template <typename T0, typename T1, typename... T1s, typename Remaining>
    requires(!mp11::mp_contains<Remaining, T1>::value)
struct mp_merge_two_impl<T0, std::tuple<T1, T1s...>, Remaining> {
    using type = typename mp_merge_two_impl<
        mp11::mp_push_back<T0, T1>,
        std::tuple<T1s...>,
        mp11::mp_push_back<Remaining, T1>>::type;
};

template <typename T0, typename Remaining>
struct mp_merge_two_impl<T0, std::tuple<>, Remaining> {
    using type = T0;
};

template <typename T0, typename T1>
using mp_merge_two = typename mp_merge_two_impl<T0, T1, T0>::type;

template <typename... Tups>
using mp_merge = mp11::mp_fold<std::tuple<Tups...>, std::tuple<>, mp_merge_two>;

template <typename T, typename V, typename Nth>
struct mp_find_nth_impl;

template <typename T, typename V, typename Nth>
    requires(Nth::value == 0)
struct mp_find_nth_impl<T, V, Nth> {
    using type = mp11::mp_find<T, V>;
};

template <typename T, typename V, typename Nth>
    requires(Nth::value > 0)
struct mp_find_nth_impl<T, V, Nth> {
    using type = typename mp_find_nth_impl<
        mp11::mp_drop<T, mp11::mp_find<T, V>>,
        V,
        mp11::mp_size_t<Nth::value - 1>>::type;
};

template <typename T, typename V, typename Nth>
using mp_find_nth = typename mp_find_nth_impl<T, V, Nth>::type;

template <typename T0, typename T1, typename T1Index>
struct mp_remap_index_impl {
    using Count = mp11::mp_count_if_q<
        mp11::mp_take_c<T1, T1Index::value + 1>,
        mp11::mp_bind_front<std::is_same, mp11::mp_at<T1, T1Index>>>;
    using Nth = mp11::mp_size_t<Count::value - 1>;
    using type = mp_find_nth<T0, mp11::mp_at<T1, T1Index>, Nth>;
};

template <typename T0, typename T1, typename T1Index>
using mp_remap_index = typename mp_remap_index_impl<T0, T1, T1Index>::type;

template <typename T0, typename T1>
using mp_remap_indices = mp11::mp_transform_q<
    mp11::mp_bind_front<mp_remap_index, T0, T1>,
    mp11::mp_iota<mp11::mp_size<T1>>>;

////////////////////////////////////////////////////////////////////////////////
///////////////////////////       TESTING     //////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

struct State {
    double sum;
    std::size_t count;
};

double avg(State& s, double v)
{
    s.sum += v;
    s.count++;
    return s.sum / s.count;
}

double avg_idx(std::vector<std::vector<State>>& states, int agg_idx, int row, double v)
{
    return avg(states[row][agg_idx], v);
}

// Vectorizable for different idxs
struct VState {
    std::vector<double> sum;
    std::vector<std::size_t> count;
};

double vavg_idx1(std::vector<VState>& s, int agg_idx, int row, double v)
{
    s[agg_idx].sum[row] += v;
    s[agg_idx].count[row]++;
    return s[agg_idx].sum[row] / s[agg_idx].count[row];
}

// Vectorizable for different agg_idx
double vavg_idx2(std::vector<VState>& s, int agg_idx, int row, double v)
{
    s[row].sum[agg_idx] += v;
    s[row].count[agg_idx]++;
    return s[row].sum[agg_idx] / s[row].count[agg_idx];
}

////////////////////////////////////////////////////////////////////////////////
///////////////////////////       TESTING     //////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

template <typename Record>
using mp_transform_record = mp11::mp_transform<std::vector, Record>;

template <typename Source>
using mp_transform_source = mp11::mp_transform<mp_transform_record, Source>;

using Record1 = std::tuple<double>;
using Record2 = std::tuple<double, uint64_t>;
using Record3 = std::tuple<uint64_t, double>;
using Record4 = std::tuple<float, double, uint64_t, double>;
using Source = std::tuple<Record1, Record2, Record3, Record4>;

template <std::size_t AggIdx, std::size_t FieldIdx>
void source(std::vector<Source> s, int row)
{
    std::get<FieldIdx>(std::get<AggIdx>(s[row]));
}

using TRecord1 = std::tuple<std::vector<double>>;
using TRecord2 = std::tuple<std::vector<double>, std::vector<uint64_t>>;
using TRecord3 = std::tuple<std::vector<uint64_t>, std::vector<double>>;
using TRecord4 =
    std::tuple<std::vector<float>, std::vector<double>, std::vector<uint64_t>, std::vector<double>>;
using ExpectedTarget = std::tuple<TRecord1, TRecord2, TRecord3, TRecord4>;
using Target = mp_transform_source<Source>;
static_assert(std::same_as<Target, ExpectedTarget>);
template <std::size_t AggIdx, std::size_t FieldIdx>
void target(Target s, int row)
{
    std::get<FieldIdx>(std::get<AggIdx>(s))[row];
}
