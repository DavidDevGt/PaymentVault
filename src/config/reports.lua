-- Reports Configuration
-- Report formatting and output options

Reports = {
  -- Monthly summary report
  monthly_summary = {
    format = "json",
    include = { "income", "expenses", "balance", "budget_status" }
  },

  -- Annual summary report
  annual_summary = {
    format = "json",
    include = { "yearly_balance", "category_trends", "monthly_averages" }
  },

  -- Expense breakdown by category
  category_breakdown = {
    format = "json",
    include = { "category_totals", "percentages", "trends" }
  }
}

-- Generate markdown formatted monthly summary
function generate_markdown_summary(month, summary_data)
  if not summary_data then
    return ""
  end

  local md = "# Resumen de Pagos: " .. month .. "\n\n"

  if summary_data.total_income and summary_data.total_income > 0 then
    md = md .. "## Ingresos\n"
    md = md .. "- **Total:** Q" .. string.format("%.2f", summary_data.total_income) .. "\n\n"
  end

  if summary_data.total_expense and summary_data.total_expense > 0 then
    md = md .. "## Gastos\n"
    md = md .. "- **Total:** Q" .. string.format("%.2f", summary_data.total_expense) .. "\n\n"
  end

  if summary_data.balance then
    md = md .. "## Balance\n"
    md = md .. "- **Neto:** Q" .. string.format("%.2f", summary_data.balance) .. "\n"
  end

  return md
end

-- Generate JSON formatted summary
function generate_json_summary(month, summary_data)
  if not summary_data then
    return "{}"
  end

  local json = '{"month":"' .. month .. '",'
  json = json .. '"total_income":' .. (summary_data.total_income or 0) .. ','
  json = json .. '"total_expense":' .. (summary_data.total_expense or 0) .. ','
  json = json .. '"balance":' .. (summary_data.balance or 0) .. '}'

  return json
end

-- Format currency value
function format_currency(amount)
  return string.format("Q%.2f", amount)
end

-- Format percentage
function format_percentage(value)
  return string.format("%.1f%%", value)
end

return Reports
