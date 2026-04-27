-- Budget Configuration
-- Monthly budget limits and alert thresholds

Budget = {
  -- Monthly limits by category
  monthly = {
    groceries = 5000.00,
    utilities = 1200.00,
    transport = 800.00,
    health = 1500.00,
    entertainment = 2000.00,
    education = 1000.00,
  },

  -- Alert threshold (percentage of limit)
  -- When spending reaches this %, trigger an alert
  alert_threshold = 0.80,

  -- Where to send alerts
  alert_channels = { "syslog", "console" },

  -- Alert configuration
  alerts = {
    enabled = true,
    on_exceed = true,
    on_warning = true,
  }
}

-- Evaluate budget status for a category
-- Returns: "OK", "WARNING", or "EXCEEDED"
function check_budget_status(category, spent_this_month)
  local limit = Budget.monthly[category]

  -- No limit set for this category
  if not limit then
    return "OK"
  end

  local percentage = spent_this_month / limit

  if percentage >= 1.0 then
    return "EXCEEDED"
  elseif percentage >= Budget.alert_threshold then
    return "WARNING"
  else
    return "OK"
  end
end

-- Check if alert should be triggered
function should_alert(category, spent, limit)
  if not Budget.alerts.enabled then
    return false
  end

  local status = check_budget_status(category, spent)

  if status == "EXCEEDED" and Budget.alerts.on_exceed then
    return true
  end

  if status == "WARNING" and Budget.alerts.on_warning then
    return true
  end

  return false
end

-- Generate alert message
function generate_alert(category, spent, limit)
  local percentage = (spent / limit) * 100
  local status = check_budget_status(category, spent)

  return {
    category = category,
    status = status,
    spent = spent,
    limit = limit,
    percentage = percentage,
    message = string.format(
      "[%s] Budget Alert for %s: %.0f%% spent (%.2f / %.2f)",
      status, category, percentage, spent, limit
    )
  }
end

return Budget
