## Guardian Council v0.91.0 — Identity Providers
Seven IdP SDK Sentinels: okta_gw, auth0_gw, keycloak_gw, azuread_gw, onelogin_gw, ping_identity_gw, jumpcloud_gw.

**Architect**: Cap-typed gates for factor count, rule chain, realm fan-out, group membership, app catalog, policy binding. Range gate for Ping session TTL — session-lifetime is the one axis where "too short" is as broken as "too long" (bad caching), which is why min/max applies.

**Sentinel**: IdPs are exactly where bitmap-style role gates would go, but at this layer we're modeling quota/fan-out not role logic. Auth0 rule-chain gate catches infinite-loop transforms before they burn the tenant's rule budget.

**Scholar**: pig owned (earlier module) → ping_identity pivots to pidg. Other 6 prefixes clean. All 7 base names clear in include/ directory. azuread_gw is the canonical compound spelling (not azure_ad_gw).

**Engineer**: 6 canonical 3-uint32 structs + 1 range (Ping). Same single-fn gate shape.

**Pathfinder**: v0.92.0 → Payment Processors (stripe_gw, paddle_gw, chargebee_gw, recurly_gw, braintree_gw, adyen_gw, square_gw) to close the SaaS commerce spine.

**Vote**: 5/5 ship.
